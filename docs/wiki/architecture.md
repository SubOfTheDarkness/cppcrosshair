# Architecture

CppCrosshair has one public command-line entry point and two private long-running components. This page describes how those pieces interact.

## Processes

- `cppcrosshair` is the public CLI and process manager.
- `cppcrosshair-editor` is the Qt 6 graphical editor.
- `cppcrosshair-overlay` draws the on-screen crosshair.

The manager starts components on demand. After installation, the private executables live under `libexec/cppcrosshair`; in a build tree, they can be located beside the manager. User scripts and desktop integrations should call only `cppcrosshair`.

## Process lifecycle and IPC

The manager communicates with each component through a per-user Unix-domain socket:

- `$XDG_RUNTIME_DIR/cppcrosshair/editor.sock`
- `$XDG_RUNTIME_DIR/cppcrosshair/overlay.sock`

When `XDG_RUNTIME_DIR` is unavailable, the IPC helper uses a private `/tmp/cppcrosshair-<uid>` directory. Lock files use `flock` to prevent duplicate component instances. Runtime directories and sockets are restricted to the current user.

## Overlay rendering

The overlay selects a backend at startup:

- **Wayland:** uses the compositor's `wlr-layer-shell` protocol and creates a transparent overlay-layer surface for each output. Its input region is empty, allowing pointer events to pass through.
- **X11 / XWayland:** uses an override-redirect window, the Shape extension and an empty input region.

The default `auto` mode prefers Wayland when layer-shell is available, then uses X11/XWayland when possible. Explicit backend selection is strict and does not silently fall back. The user-facing CLI remains the same for both backends.

## Configuration and logs

User configuration is stored under `$XDG_CONFIG_HOME/cppcrosshair/`, or `~/.config/cppcrosshair/` when unset.

Logs are stored under `$XDG_STATE_HOME/cppcrosshair/`, or `~/.local/state/cppcrosshair/` when unset. Each component starts with a fresh log file when launched as a new process.

For user-facing settings and diagnostic commands, see [Configuration](configuration.md) and [Troubleshooting](troubleshooting.md).
