# Troubleshooting

Start with the component status, then inspect its log. The CLI reports the active overlay backend and the reason a startup request failed.

## The command is not found

Check whether the executable is on your `PATH`:

```sh
command -v cppcrosshair
```

CMake installs to `/usr/local` by default, so the executable is normally `/usr/local/bin/cppcrosshair`. If you installed to a custom prefix, make sure that prefix's `bin` directory is on your `PATH`.

## Check component status

```sh
cppcrosshair status
cppcrosshair editor status
cppcrosshair overlay status
```

The overlay status also reports which rendering backend is active.

## Read component logs

Print the current log:

```sh
cppcrosshair editor log
cppcrosshair overlay log
```

Follow new entries while reproducing a problem:

```sh
cppcrosshair editor log --follow
cppcrosshair overlay log --follow
```

Logs are stored in `$XDG_STATE_HOME/cppcrosshair/`, or in `~/.local/state/cppcrosshair/` when `XDG_STATE_HOME` is unset. Each component's log is recreated when that component starts as a new process. If you need output from a failing launch, start following the log before restarting the component.

## The editor does not start

1. Run `cppcrosshair editor status`.
2. Read the editor log with `cppcrosshair editor log`.
3. Make sure you are running from a graphical desktop session and that its display environment is available to the process.
4. If the editor was installed manually, check that the private editor executable exists under the installation prefix's `libexec/cppcrosshair/` directory.

## The overlay does not start

1. Run `cppcrosshair overlay status` and inspect `cppcrosshair overlay log`.
2. Check that the requested backend was included in the build.
3. For Wayland, check `WAYLAND_DISPLAY` and whether the compositor advertises the `wlr-layer-shell` protocol.
4. For X11/XWayland, check that `DISPLAY` is set and points to a working display.
5. If you explicitly selected a backend, retry with `--backend auto`.

An explicit `--backend wayland` or `--backend x11` request is strict: the application does not silently switch to another backend. See [Overlay backends](overlay-backends.md).

## The overlay is running but not visible

Check `cppcrosshair overlay status`, then make it visible:

```sh
cppcrosshair overlay show
```

The `hide` command hides the overlay without stopping its process. The `toggle` command changes visibility; the `switch` command starts or stops the process.

## The crosshair does not reflect recent edits

The overlay reads the XPM image and offsets when its process starts. Save the changes in the editor, then restart the overlay:

```sh
cppcrosshair overlay restart
```

## The interface language is not what you expected

Check the configured and effective language:

```sh
cppcrosshair language
```

Choose `system`, `en` or `ru` explicitly when needed. The `system` setting uses Russian for Russian system locales and English otherwise. See [Configuration](configuration.md).

## More information

- [Installation and building](installation.md) — build dependencies and install locations.
- [User guide](user-guide.md) — editor workflow and overlay commands.
- [Configuration](configuration.md) — image path, offsets and language.
- [Overlay backends](overlay-backends.md) — backend requirements and selection.
