# Troubleshooting

Use the CLI status commands first, then inspect the relevant component log.

## Check component status

```sh
cppcrosshair status
cppcrosshair editor status
cppcrosshair overlay status
```

The overlay status also reports which rendering backend is active.

## Read logs

Print the current log:

```sh
cppcrosshair editor log
cppcrosshair overlay log
```

Follow new log entries:

```sh
cppcrosshair editor log --follow
cppcrosshair overlay log --follow
```

Logs are stored in:

- {tick}$XDG_STATE_HOME/cppcrosshair/editor.log{tick}
- {tick}$XDG_STATE_HOME/cppcrosshair/overlay.log{tick}

When {tick}XDG_STATE_HOME{tick} is unset, the directory is {tick}~/.local/state/cppcrosshair/{tick}. A component log is recreated whenever that component starts as a new process.

## Overlay does not start

1. Run {tick}cppcrosshair overlay status{tick} and inspect {tick}cppcrosshair overlay log{tick}.
2. Check that the selected backend was included in the build.
3. For Wayland, check {tick}WAYLAND_DISPLAY{tick} and whether the compositor provides {tick}wlr-layer-shell{tick}.
4. For X11/XWayland, check that {tick}DISPLAY{tick} is available.
5. If you explicitly selected a backend, try {tick}--backend auto{tick} to use automatic selection.

An explicit backend request does not silently fall back to another backend. See [Overlay backends](overlay-backends.md).

## The crosshair does not reflect recent edits

The overlay reads the image and offsets when its process starts. Save the changes in the editor, then restart the overlay:

```sh
cppcrosshair overlay restart
```

## More information

- [User guide](user-guide.md) — everyday commands and workflow.
- [Configuration](configuration.md) — image path and offset settings.
- [Overlay backends](overlay-backends.md) — backend requirements and selection.
