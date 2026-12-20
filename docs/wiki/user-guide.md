# User guide

This guide covers the normal workflow after CppCrosshair has been installed. For build instructions, see [Installation and building](installation.md).

## First launch

1. Open the editor:

   ```sh
   cppcrosshair editor start
   ```

2. Draw a crosshair or import an existing XPM image.
3. Adjust its appearance and center offsets, then save it.
4. Start the overlay:

   ```sh
   cppcrosshair overlay start
   ```

5. To show or hide it later, use:

   ```sh
   cppcrosshair overlay toggle
   ```

The editor and overlay are started on demand. You do not need to launch a separate daemon.

## Editing a crosshair

The editor is the graphical interface for creating and adjusting the crosshair. The default image is stored as `crosshair.xpm` in the user configuration directory.

You can also configure an existing XPM file through `xpm_path`. The image path and center offsets are stored in `config.ini`; see [Configuration](configuration.md) for the file format and locations.

The overlay reads the image and offsets when its process starts. After saving edits while the overlay is already running, apply them by restarting the overlay:

```sh
cppcrosshair overlay restart
```

## Editor controls

| Command | Action |
| --- | --- |
| `cppcrosshair editor start` | Start the editor or raise its existing window. |
| `cppcrosshair editor stop` | Stop the editor. |
| `cppcrosshair editor restart` | Restart the editor process. |
| `cppcrosshair editor status` | Show whether the editor is running. |
| `cppcrosshair editor switch` | Start the editor if stopped; otherwise stop it. |
| `cppcrosshair editor log` | Print the current editor log. |

## Overlay controls

| Command | Action |
| --- | --- |
| `cppcrosshair overlay start` | Start the overlay. |
| `cppcrosshair overlay stop` | Stop the overlay process. |
| `cppcrosshair overlay restart` | Restart the overlay process. |
| `cppcrosshair overlay status` | Show status and the active backend. |
| `cppcrosshair overlay show` | Show the overlay, starting it if needed. |
| `cppcrosshair overlay hide` | Hide it without stopping the process. |
| `cppcrosshair overlay toggle` | Toggle visibility; start visibly if stopped. |
| `cppcrosshair overlay switch` | Stop a running overlay or start a stopped one. |
| `cppcrosshair overlay log` | Print the current overlay log. |

The distinction is important: `overlay toggle` changes visibility, while `overlay switch` starts or stops the process.

To select a backend, append `--backend auto`, `--backend wayland` or `--backend x11` to `start`, `restart`, `show` or `toggle`. See [Overlay backends](overlay-backends.md).

## Language

Show or change the interface language:

```sh
cppcrosshair language
cppcrosshair language system
cppcrosshair language en
cppcrosshair language ru
```

The editor also has a language selector in its Settings tab. Changes are saved and sent to already running editor and overlay processes. The `system` setting uses Russian for Russian system locales and English otherwise. See [Configuration](configuration.md) for details.

## Help

The CLI provides focused help for each command group:

```sh
cppcrosshair --help
cppcrosshair editor --help
cppcrosshair overlay --help
cppcrosshair editor log --help
cppcrosshair overlay log --help
```

For shortcuts and desktop autostart, see [Compositor integration](compositor-integration.md). For status and log-based diagnosis, see [Troubleshooting](troubleshooting.md).
