# Configuration

CppCrosshair stores user settings and the default crosshair image in a per-user configuration directory.

## Configuration directory

The application uses:

- `$XDG_CONFIG_HOME/cppcrosshair/` when `XDG_CONFIG_HOME` is set.
- `~/.config/cppcrosshair/` otherwise.

## Files

| File | Purpose |
| --- | --- |
| `config.ini` | Interface language, image path, backend preference and center offsets. |
| `crosshair.xpm` | Default crosshair image. |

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
- `backend`: preferred overlay backend for the interactive terminal menu (`auto`, `wayland`, `x11` or `win32`, depending on the build). The default is `auto`. Changing this setting does not restart an already running overlay; it takes effect the next time the overlay starts.

The image path may point to another XPM file. Keep that file available while the overlay is running. The editor saves the image and offsets to the same configuration directory.

## Shortcuts

Global shortcuts are not configured in `config.ini`. Set them in your desktop environment's keyboard shortcut settings; see the [Keyboard shortcuts section of the user guide](user-guide.md#keyboard-shortcuts).
