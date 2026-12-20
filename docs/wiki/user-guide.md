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

The editor is the graphical interface for creating and adjusting the crosshair. The default image is stored as {tick}crosshair.xpm{tick} in the user configuration directory.

You can also configure an existing XPM file through {tick}xpm_path{tick}. The image path and center offsets are stored in {tick}config.ini{tick}; see [Configuration](configuration.md) for the file format and locations.

The overlay reads the image and offsets when its process starts. After saving edits while the overlay is already running, apply them by restarting the overlay:

```sh
cppcrosshair overlay restart
```

## Editor controls

| Command | Action |
| --- | --- |
| {tick}cppcrosshair editor start{tick} | Start the editor or raise its existing window. |
| {tick}cppcrosshair editor stop{tick} | Stop the editor. |
| {tick}cppcrosshair editor restart{tick} | Restart the editor process. |
| {tick}cppcrosshair editor status{tick} | Show whether the editor is running. |
| {tick}cppcrosshair editor switch{tick} | Start the editor if stopped; otherwise stop it. |
| {tick}cppcrosshair editor log{tick} | Print the current editor log. |

## Overlay controls

| Command | Action |
| --- | --- |
| {tick}cppcrosshair overlay start{tick} | Start the overlay. |
| {tick}cppcrosshair overlay stop{tick} | Stop the overlay process. |
| {tick}cppcrosshair overlay restart{tick} | Restart the overlay process. |
| {tick}cppcrosshair overlay status{tick} | Show status and the active backend. |
| {tick}cppcrosshair overlay show{tick} | Show the overlay, starting it if needed. |
| {tick}cppcrosshair overlay hide{tick} | Hide it without stopping the process. |
| {tick}cppcrosshair overlay toggle{tick} | Toggle visibility; start visibly if stopped. |
| {tick}cppcrosshair overlay switch{tick} | Stop a running overlay or start a stopped one. |
| {tick}cppcrosshair overlay log{tick} | Print the current overlay log. |

The distinction is important: {tick}overlay toggle{tick} changes visibility, while {tick}overlay switch{tick} starts or stops the process.

To select a backend, append {tick}--backend auto{tick}, {tick}--backend wayland{tick} or {tick}--backend x11{tick} to {tick}start{tick}, {tick}restart{tick}, {tick}show{tick} or {tick}toggle{tick}. See [Overlay backends](overlay-backends.md).

## Language

Show or change the interface language:

```sh
cppcrosshair language
cppcrosshair language system
cppcrosshair language en
cppcrosshair language ru
```

The editor also has a language selector in its Settings tab. Changes are saved and sent to already running editor and overlay processes. The {tick}system{tick} setting uses Russian for Russian system locales and English otherwise. See [Configuration](configuration.md) for details.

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
