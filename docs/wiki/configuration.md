# Configuration

CppCrosshair stores user settings and the default crosshair image in a per-user application configuration directory. The exact base directory is selected using Qt's platform-aware standard paths.

## Configuration directory and files

The application uses a directory named `cppcrosshair` inside the current user's configuration location.

| File | Purpose |
| --- | --- |
| `config.ini` | Interface language, image path, backend preference and center offsets. |
| `crosshair.xpm` | Default crosshair image. |

On Linux, the configuration directory follows `XDG_CONFIG_HOME`, or `~/.config/cppcrosshair/` when `XDG_CONFIG_HOME` is unset. On Windows, it is stored in the current user's Qt/Windows application configuration location.

## config.ini

The file is organized into `[General]` and `[Overlay]` sections. Example:

```ini
[General]
language = system

[Overlay]
xpm_path = /home/user/.config/cppcrosshair/crosshair.xpm
offset_x = 0
offset_y = 0
backend = auto
```

The image path in the example is Linux-style. On Windows, use a Windows path; the application accepts native path separators.

### General settings

- `language`: `system`, `en` or `ru`. The default is `system`; Russian system locales use Russian, other locales use English.

The language can also be changed from the CLI:

```sh
cppcrosshair language
cppcrosshair language system
cppcrosshair language en
cppcrosshair language ru
```

The editor provides the same selector in its Settings tab. A language change is saved and sent to already running components.

### Overlay settings

- `xpm_path`: path to the crosshair XPM file. By default, this is `crosshair.xpm` in the configuration directory.
- `offset_x`: horizontal shift from screen center. Positive values move right.
- `offset_y`: vertical shift from screen center. Positive values move down.
- `backend`: preferred backend used when the TUI starts the overlay. The default is `auto`. Linux accepts `auto`, `wayland` and `x11` (subject to build options); Windows accepts `auto` and `win32`.

Changing the backend preference does not restart an already running overlay. It takes effect the next time the overlay starts. To change the backend of a running overlay, stop and start it again or use `cppcrosshair overlay restart --backend <backend>`.

The image path may point to another XPM file. Keep that file available while the overlay is running. The editor saves the image and offsets to the same configuration directory.

## Logs and state

Component logs are stored in the application's per-user state directory. On Linux this is `$XDG_STATE_HOME/cppcrosshair/`, or `~/.local/state/cppcrosshair/` when `XDG_STATE_HOME` is unset. On Windows, Qt's per-user state/data location is used.

The log files are named `overlay.log` and `editor.log`.

## Shortcuts

Global shortcuts are not configured in `config.ini`. Set them in your desktop environment, window manager or compositor; see the [Keyboard shortcuts section of the user guide](user-guide.md#keyboard-shortcuts).
