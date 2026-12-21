# User guide

This guide covers the interactive terminal UI, the graphical editor, overlay controls and keyboard shortcuts. For build and installation instructions on Linux and Windows, see [Installation and building](installation.md).

## First launch: terminal UI

Run the command without arguments:

```sh
cppcrosshair
```

When launched from an interactive terminal, this opens the TUI. It is the central place to manage both application components without memorizing CLI commands.

Use **Up/Down** to move through the menu and **Enter** to activate the selected item. Press **Q** to leave the TUI. Quitting the menu does not stop the editor or overlay; components that are already running continue in the background.

The menu is organized into three sections:

### Overlay

- **Show / Hide** changes overlay visibility. If the overlay is stopped, choosing Show starts it visibly.
- **Start / Stop** controls the overlay process itself. Hiding the overlay does not stop its process.
- **Backend** opens a submenu for choosing the preferred rendering backend.
- **Status** reports whether the overlay is running and, when available, its backend and visibility.

### Editor

- **Start / Stop** starts the graphical editor or asks the running editor process to close.
- **Status** reports whether the editor is running.

Starting an editor that is already running activates its existing window rather than opening a second instance.

### Logs

The two log entries open separate live viewers for the overlay and editor. The viewer initially displays recent lines and follows new entries automatically. Press **Esc** to return to the main menu.

The TUI uses the same platform-aware backend list as the CLI: Linux builds show the enabled Wayland/X11 choices, while Windows builds show Win32. The selected backend is saved to the configuration file and is used the next time the overlay starts. Changing it does not restart a running overlay.

If standard input or output is not an interactive terminal, the no-argument command prints CLI help instead of opening the TUI.

## Create or edit a crosshair

Start the graphical editor:

```sh
cppcrosshair editor start
```

The editor provides a 32×32 pixel canvas. Choose a color from the palette, click or drag on the canvas to draw, and use the eraser to remove pixels. Adjust the X and Y offsets to move the crosshair relative to the center of the screen.

- **Save** writes the XPM image and the current offsets.
- **Clear All** clears the canvas.
- **Cancel** reloads the last saved image and offsets.
- The Settings tab contains the interface language selector and About information.

The editor does not manage overlay processes or global keyboard shortcuts; those functions are handled by the CLI, TUI and desktop environment. The editor currently loads the configured XPM path and does not provide a file-picker import button. The supported crosshair format is a 32×32 XPM using the application's palette.

## Overlay controls

The overlay is a separate process. It displays the saved image at the center of the primary display, adjusted by the saved X and Y offsets. Pointer input passes through the overlay.

| Command | Action |
| --- | --- |
| `cppcrosshair overlay start` | Start the overlay process. |
| `cppcrosshair overlay stop` | Stop the overlay process. |
| `cppcrosshair overlay restart` | Restart the process and reload the saved image, offsets and backend choice. |
| `cppcrosshair overlay status` | Show whether the overlay is running, its backend and visibility. |
| `cppcrosshair overlay show` | Show the overlay, starting it if needed. |
| `cppcrosshair overlay hide` | Hide it without stopping the process. |
| `cppcrosshair overlay toggle` | Toggle visibility; start visibly if the overlay is stopped. |
| `cppcrosshair overlay switch` | Start the overlay if stopped; otherwise stop its process. |

Use `toggle` for a shortcut that shows or hides the crosshair. Use `switch` when you want one command to start and stop the overlay process.

## Keyboard shortcuts

CppCrosshair does not register global hotkeys itself. Configure shortcuts in your desktop environment, window manager or compositor and bind them to a CLI command.

For example, bind a key combination to:

```sh
cppcrosshair overlay toggle
```

You can use `cppcrosshair overlay switch` instead if the shortcut should start and stop the overlay process.

On Linux, desktop environments usually provide a **Keyboard Shortcuts** or **Custom Shortcuts** settings page. Tiling window managers and compositors typically provide their own key-binding configuration. The exact syntax depends on the environment.

## Select the rendering backend

The default is `auto`. The available explicit backend depends on the operating system.

### Linux

```sh
cppcrosshair overlay start --backend wayland
cppcrosshair overlay start --backend x11
cppcrosshair overlay restart --backend auto
```

Wayland requires a Wayland session and a compositor that supports `wlr-layer-shell`. X11/XWayland requires a usable `DISPLAY`. In `auto` mode, Wayland is preferred when layer-shell is available, with X11/XWayland as a fallback.

### Windows

The Windows build uses the native Win32 backend:

```powershell
cppcrosshair.exe overlay start --backend win32
cppcrosshair.exe overlay restart --backend auto
```

The Windows `auto` choice selects Win32. Linux backend names are not available in a Windows build, and `win32` is not available in a Linux build.

An explicitly selected backend does not silently fall back to another one. Check the active backend with `cppcrosshair overlay status`.

See [Overlay backends](overlay-backends.md) for implementation and runtime details.

## Interface language

Show the current language or change it from the CLI:

```sh
cppcrosshair language
cppcrosshair language system
cppcrosshair language en
cppcrosshair language ru
```

The editor also has a language selector in its **Settings** tab. The `system` setting uses Russian on Russian system locales and English otherwise. The selected language is saved and can be reloaded by already running components.

## Editor and general commands

| Command | Action |
| --- | --- |
| `cppcrosshair editor start` | Start the editor or activate its existing window. |
| `cppcrosshair editor stop` | Stop the editor process. |
| `cppcrosshair editor restart` | Restart the editor. |
| `cppcrosshair editor status` | Show editor status. |
| `cppcrosshair editor switch` | Start the editor if stopped; otherwise stop it. |
| `cppcrosshair editor log` | Print the editor log. |
| `cppcrosshair overlay log` | Print the overlay log. |
| `cppcrosshair status` | Show the status of both components. |
| `cppcrosshair version` | Print the application version. |

Append `--follow` to an editor or overlay `log` command to follow new entries. Use **Ctrl+C** to stop following.

For all available options, run:

```sh
cppcrosshair --help
cppcrosshair editor --help
cppcrosshair overlay --help
```

For configuration file locations and setting details, see [Configuration](configuration.md). For common startup problems, see [Troubleshooting](troubleshooting.md).
