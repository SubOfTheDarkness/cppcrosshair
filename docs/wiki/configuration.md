# Configuration

CppCrosshair stores user settings and the default crosshair image in a per-user configuration directory.

## Configuration directory

The application uses:

- {tick}$XDG_CONFIG_HOME/cppcrosshair/{tick} when {tick}XDG_CONFIG_HOME{tick} is set.
- {tick}~/.config/cppcrosshair/{tick} otherwise.

## Files

| File | Purpose |
| --- | --- |
| {tick}config.ini{tick} | Interface language, image path and center offsets. |
| {tick}crosshair.xpm{tick} | Default crosshair image. |

## config.ini

The file is organized into {tick}[General]{tick} and {tick}[Overlay]{tick} sections. Example:

```ini
[General]
language = system

[Overlay]
xpm_path = /home/user/.config/cppcrosshair/crosshair.xpm
offset_x = 0
offset_y = 0
```

### General settings

- {tick}language{tick}: {tick}system{tick}, {tick}en{tick} or {tick}ru{tick}. The default is {tick}system{tick}; Russian system locales use Russian, other locales use English.

The language can also be changed from the CLI:

```sh
cppcrosshair language
cppcrosshair language system
cppcrosshair language en
cppcrosshair language ru
```

The editor provides the same selector in its Settings tab. A language change is saved and sent to already running components.

### Overlay settings

- {tick}xpm_path{tick}: path to the crosshair XPM file. By default, this is {tick}crosshair.xpm{tick} in the configuration directory.
- {tick}offset_x{tick}: horizontal shift from screen center. Positive values move right.
- {tick}offset_y{tick}: vertical shift from screen center. Positive values move down.

The image path may point to another XPM file. Keep that file available while the overlay is running. The editor saves the image and offsets to the same configuration directory.

## Shortcuts

Global shortcuts are not configured in {tick}config.ini{tick}. They belong to the compositor or desktop environment. See [Compositor integration](compositor-integration.md).
