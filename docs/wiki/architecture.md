# Architecture

CppCrosshair is a cross-platform application for Linux and Windows. It consists of a public command-line manager, a graphical editor and a separate overlay process. The manager controls both components and exposes an interactive terminal UI when launched without arguments.

## Application components

- `cppcrosshair` is the public entry point. It provides the CLI, the terminal UI (TUI), process management and backend selection.
- `cppcrosshair-editor` is the Qt 6 graphical pixel-art editor.
- `cppcrosshair-overlay` loads the saved crosshair and renders it using the platform's native overlay backend.

The manager starts the editor and overlay as separate processes. This keeps the editor lifecycle independent from the overlay and lets the overlay continue running after the manager or TUI exits.

On Linux, installed component executables are placed under `libexec/cppcrosshair`. On Windows, the manager looks for the component executables beside itself; the portable build therefore places all three executables in the same `bin` directory.

## Process management and IPC

The manager and each component communicate through Qt's local IPC facilities. The editor and overlay each expose a local server with a small command protocol for operations such as:

- `STATUS` / `PING` — report whether the component is running.
- `STOP` — request a graceful component shutdown.
- `RELOAD_LANGUAGE` — reload the selected translation.
- Editor-specific `ACTIVATE` — raise the existing editor window.
- Overlay-specific `SHOW`, `HIDE` and `TOGGLE` — control visibility without restarting the overlay.

Instance locks prevent two copies of the same component from starting simultaneously. On Linux, IPC endpoints and lock files live in a private per-user runtime directory based on `XDG_RUNTIME_DIR`, with a private temporary-directory fallback. On Windows, Qt's local IPC endpoint is used and lock files are stored in the application's per-user state directory.

The manager launches detached component processes. On Windows it suppresses an extra console window for those background processes and redirects their output to the component log.

## Interactive terminal UI

Running `cppcrosshair` with no arguments starts the TUI when standard input and output are interactive terminals. If no interactive terminal is available, the program prints the regular CLI help instead.

The TUI is implemented directly with terminal input handling and ANSI/virtual-terminal sequences; it does not depend on a separate TUI framework. It supports Linux terminals and the Windows console. The main screen displays:

- Overlay visibility action (Show or Hide) and process action (Start or Stop).
- Overlay backend selection and current running/backend/visibility status.
- Editor Start/Stop action and current status.
- Separate live log viewers for the overlay and editor.
- A quit action that leaves running components untouched.

The backend submenu contains only backends compiled for the current platform. Selecting a backend saves it in the user configuration; it does not restart an already running overlay. The log viewer starts with recent log lines and follows new entries until the user returns to the menu.

## Overlay rendering

The overlay backend is selected when the overlay process starts.

### Linux

- **Wayland:** uses the compositor's `wlr-layer-shell` protocol and creates a transparent overlay-layer surface. Its input region is empty so pointer input passes through.
- **X11 / XWayland:** uses an override-redirect window, the Shape extension and an empty input region.

In `auto` mode, the Linux overlay prefers Wayland when a usable layer-shell protocol is available, then falls back to X11/XWayland when possible. An explicitly requested backend is strict and does not silently fall back.

### Windows

The Windows backend uses a native Win32 layered popup window with per-pixel alpha. It is kept topmost, does not activate or take focus, and returns `HTTRANSPARENT` for hit testing so mouse input can pass through. The crosshair is positioned at the center of the primary monitor with the configured offsets. Display-change and DPI-change messages trigger a position update, and the process enables per-monitor DPI awareness (V2).

Windows builds include the Win32 backend; Linux builds include the selected X11 and/or Wayland backends. The backend names are platform-specific: Linux offers `auto`, `wayland` and/or `x11`; Windows offers `auto` and `win32`.

## Configuration, paths and logs

Settings and the default image are stored in the current user's application configuration directory, using Qt's platform-aware standard paths. The configuration is held in `config.ini`; the default crosshair image is `crosshair.xpm`.

Component logs are stored in the application's per-user state directory. On Linux this follows `XDG_STATE_HOME`, or `~/.local/state/cppcrosshair/` when unset. On Windows the application uses Qt's per-user state/data location.

For user-facing settings and diagnostic commands, see [Configuration](configuration.md) and [Troubleshooting](troubleshooting.md).
