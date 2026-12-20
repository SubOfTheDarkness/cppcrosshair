# Configuration

CppCrosshair stores its configuration in:

```text
$XDG_CONFIG_HOME/cppcrosshair/
```

When `XDG_CONFIG_HOME` is unset, it uses `~/.config/cppcrosshair/`.

## Files

- `config.ini` — image path and center offsets.
- `crosshair.xpm` — default image path used when no `xpm_path` is configured.

The image path can point to another XPM file. Keep the referenced file
available for as long as the overlay is running.

## config.ini

Example:

```ini
[Overlay]
xpm_path = /home/user/.config/cppcrosshair/crosshair.xpm
offset_x = 0
offset_y = 0
```

- `xpm_path`: path to the crosshair image.
- `offset_x`: horizontal shift from the center. Positive values move right.
- `offset_y`: vertical shift from the center. Positive values move down.

The legacy `hotkey` option is ignored. Global shortcuts are owned by the
compositor or desktop environment; see [Compositor integration](compositor-integration.md).

The editor saves the image and offsets to the same configuration directory.
