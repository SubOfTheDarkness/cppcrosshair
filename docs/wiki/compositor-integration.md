# Compositor integration

Global shortcuts are handled by the compositor or desktop environment. Bind them to the public {tick}cppcrosshair{tick} CLI; there is no need to expose or call the private component executables.

## Global shortcut examples

### Niri

Add this binding to {tick}~/.config/niri/config.kdl{tick}:

```kdl
Mod+Shift+C { spawn "cppcrosshair" "overlay" "toggle"; }
```

### Hyprland

Add this binding to {tick}~/.config/hypr/hyprland.conf{tick}:

```ini
bind = SUPER SHIFT, C, exec, cppcrosshair overlay toggle
```

### Sway

Add this binding to {tick}~/.config/sway/config{tick}:

```ini
bindsym $mod+Shift+c exec cppcrosshair overlay toggle
```

The examples use {tick}overlay toggle{tick}, which starts the overlay visibly when it is stopped and otherwise switches its visibility.

## Launch the editor from the application menu

The installed desktop entry launches:

```sh
cppcrosshair editor start
```

You can use the same command in your desktop environment's autostart configuration if you want the editor to open when you log in. The overlay itself can be started separately or on demand through the shortcut above.
