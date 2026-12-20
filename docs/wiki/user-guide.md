# CLI and user guide

## First run

1. Start the editor with `cppcrosshair editor start`.
2. Draw or import the crosshair and save it.
3. Start the overlay with `cppcrosshair overlay start`.
4. Bind a compositor shortcut to `cppcrosshair overlay toggle`.

The overlay starts when first requested. It is not necessary to start a separate
daemon manually. The overlay reads its image and offsets at startup; after
saving changes in an already open editor, reload them with
`cppcrosshair overlay restart`.

## Commands

```sh
cppcrosshair help
cppcrosshair version
cppcrosshair status

cppcrosshair editor start
cppcrosshair editor stop
cppcrosshair editor restart
cppcrosshair editor status

cppcrosshair overlay start
cppcrosshair overlay stop
cppcrosshair overlay restart
cppcrosshair overlay status
cppcrosshair overlay show
cppcrosshair overlay hide
cppcrosshair overlay toggle
```

`editor start` also raises the existing editor window when it is already
running. `overlay toggle` starts the overlay visibly when it is not running;
otherwise it switches its visibility.

## Logs

When a component fails to start, inspect:

- `$XDG_STATE_HOME/cppcrosshair/editor.log`
- `$XDG_STATE_HOME/cppcrosshair/overlay.log`

If `XDG_STATE_HOME` is unset, logs are in `~/.local/state/cppcrosshair/`.
