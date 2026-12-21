# User guide

This guide explains how to create a crosshair, run the overlay and bind a keyboard shortcut to it. For build and installation instructions, see [Installation and building](installation.md).

## First launch

Run `cppcrosshair` without arguments to open the interactive terminal menu. It provides overlay visibility and process controls, editor start/stop, backend selection, and live log views. Use the arrow keys and Enter to navigate; press `Q` to leave the menu without stopping running components. All existing command-line commands remain available.

Start the editor:

```sh
cppcrosshair editor start
```

The editor opens with a 32×32 pixel canvas. Choose a color from the palette, click or drag on the canvas to draw, and use the eraser to remove pixels. Adjust the X and Y offsets to move the crosshair relative to the center of the screen.

Press **Save** to write the crosshair image and settings. **Clear All** clears the canvas. **Cancel** reloads the last saved image and offsets.

Start the overlay:

```sh
cppcrosshair overlay start
```

The crosshair appears at the center of the screen, adjusted by the saved offsets. Mouse input passes through the overlay to the application underneath it.

The editor loads the XPM file configured by `xpm_path`. To use an existing image, set that path in `config.ini` before starting the editor. The editor expects a 32×32 XPM using the palette format supported by CppCrosshair; it does not currently provide a file-picker import button. See [Configuration](configuration.md) for the file location and settings.

## Overlay controls

| Command | Action |
| --- | --- |
| `cppcrosshair overlay start` | Start the overlay. |
| `cppcrosshair overlay stop` | Stop the overlay process. |
| `cppcrosshair overlay restart` | Restart the overlay process and reload the saved image and offsets. |
| `cppcrosshair overlay status` | Show whether the overlay is running and which backend it uses. |
| `cppcrosshair overlay show` | Show the overlay, starting it if needed. |
| `cppcrosshair overlay hide` | Hide it without stopping the process. |
| `cppcrosshair overlay toggle` | Toggle visibility; start visibly if the overlay is stopped. |
| `cppcrosshair overlay switch` | Start the overlay if stopped; otherwise stop its process. |

Use `toggle` when you want a shortcut to show or hide the crosshair. Use `switch` when you want a shortcut to start or stop the overlay process.

## Keyboard shortcuts

Keyboard shortcuts are configured by your desktop environment or compositor, not by CppCrosshair.

Most desktop environments provide a graphical **Keyboard Shortcuts** or **Custom Shortcuts** settings page. This is the recommended way to create a global shortcut: add a new custom command, assign the key combination you want, and set its command to:

```sh
cppcrosshair overlay toggle
```

You can replace `toggle` with another overlay command. For example, `cppcrosshair overlay switch` starts the overlay when it is stopped and stops the running process when pressed again.

If u dont have this thing (mb u have tiling compositor), use bind configuration in your config file respective.

For example, Hyprland:

```lua
hl.bind("SUPER + SHIFT + C", hl.dsp.exec_cmd("cppcrosshair overlay switch"))
```

Binds **Super + Shift + C** to the `switch` command.
For other DE/WM, refer to the documentation for custom bindings appropriate for your case.

## Select the rendering backend

By default, CppCrosshair selects the best available backend automatically: native Wayland with `wlr-layer-shell`, then X11/XWayland if available.

To choose one explicitly when starting or restarting the overlay:

```sh
cppcrosshair overlay start --backend wayland
cppcrosshair overlay start --backend x11
cppcrosshair overlay restart --backend auto
```

An explicit backend request does not silently fall back to another backend. The Wayland backend requires a Wayland session and a compositor that supports `wlr-layer-shell`. The X11 backend requires `DISPLAY`. Check the selected backend with `cppcrosshair overlay status`.

See [Overlay backends](overlay-backends.md) for more details.

## Interface language

Show the current language or change it from the CLI:

```sh
cppcrosshair language
cppcrosshair language system
cppcrosshair language en
cppcrosshair language ru
```

The editor also has a language selector in its **Settings** tab. The `system` setting uses Russian on Russian system locales and English otherwise. Changes are saved and sent to already running components.

## Editor and general commands

| Command | Action |
| --- | --- |
| `cppcrosshair editor start` | Start the editor or raise its existing window. |
| `cppcrosshair editor stop` | Stop the editor. |
| `cppcrosshair editor restart` | Restart the editor. |
| `cppcrosshair editor status` | Show editor status. |
| `cppcrosshair editor switch` | Start the editor if stopped; otherwise stop it. |
| `cppcrosshair editor log` | Print the editor log. |
| `cppcrosshair overlay log` | Print the overlay log. |
| `cppcrosshair status` | Show the status of both components. |
| `cppcrosshair version` | Print the application version. |

Append `--follow` to an editor or overlay `log` command to follow new entries. Use `Ctrl+C` to stop following.

For all available options, run:

```sh
cppcrosshair --help
cppcrosshair editor --help
cppcrosshair overlay --help
```

For configuration file locations and setting details, see [Configuration](configuration.md). For common startup problems, see [Troubleshooting](troubleshooting.md).
