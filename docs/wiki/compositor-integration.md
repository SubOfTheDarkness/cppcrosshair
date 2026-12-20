# Compositor integration

Global shortcuts belong to the compositor, not to the editor or overlay.
This keeps process control out of the rendering component and works across
desktop environments.

## Niri

Add a binding to `~/.config/niri/config.kdl`:

```kdl
Mod+Shift+C { spawn "cppcrosshair" "overlay" "toggle"; }
```

## Hyprland

Add a binding to `~/.config/hypr/hyprland.conf`:

```ini
bind = SUPER SHIFT, C, exec, cppcrosshair overlay toggle
```

## Sway

Add a binding to `~/.config/sway/config`:

```ini
bindsym $mod+Shift+c exec cppcrosshair overlay toggle
```

## Start the editor from the application menu

The installed desktop entry launches `cppcrosshair editor start`. It can also
be added to a desktop environment's autostart using the same command.

Do not bind shortcuts to `cppcrosshair-overlay` or
`cppcrosshair-editor`; those are private implementation binaries installed
under `libexec`.
