# CLI and user guide

## First run

1. Start the editor with \`cppcrosshair editor start\`.
2. Draw or import the crosshair and save it.
3. Start the overlay with \`cppcrosshair overlay start\`.
4. Bind a compositor shortcut to \`cppcrosshair overlay toggle\`.

The overlay starts when first requested. It is not necessary to start a separate
daemon manually. The overlay reads its image and offsets at startup; after
saving changes in an already open editor, reload them with
\`cppcrosshair overlay restart\`.

## Help

The global help lists the top-level commands:

\`\`\`sh
cppcrosshair --help
cppcrosshair help
\`\`\`

Each component has its own focused help:

\`\`\`sh
cppcrosshair editor --help
cppcrosshair editor help

cppcrosshair overlay --help
cppcrosshair overlay help
\`\`\`

Help for log options is available separately:

\`\`\`sh
cppcrosshair editor log --help
cppcrosshair overlay log --help
\`\`\`

Invalid commands print the specific error and point to the relevant help
command; they do not dump help automatically.

## Commands

\`\`\`sh
cppcrosshair version
cppcrosshair status

cppcrosshair editor start
cppcrosshair editor stop
cppcrosshair editor restart
cppcrosshair editor status
cppcrosshair editor switch
cppcrosshair editor log
cppcrosshair editor log --follow

cppcrosshair overlay start
cppcrosshair overlay start --backend wayland
cppcrosshair overlay start --backend x11
cppcrosshair overlay stop
cppcrosshair overlay restart
cppcrosshair overlay restart --backend wayland
cppcrosshair overlay restart --backend x11
cppcrosshair overlay status
cppcrosshair overlay show
cppcrosshair overlay hide
cppcrosshair overlay toggle
cppcrosshair overlay switch
cppcrosshair overlay log
cppcrosshair overlay log -f
\`\`\`

\`editor start\` also raises the existing editor window when it is already
running. \`overlay toggle\` starts the overlay visibly when it is not running;
otherwise it switches its visibility. The switch command starts a stopped
component or stops a running one. For the overlay, it stops the process rather
than merely hiding the overlay.

## Language

Show the current language setting or change it:

```sh
cppcrosshair language
cppcrosshair language ru
cppcrosshair language en
cppcrosshair language system
```

The editor also has a language selector in its Settings tab. The choice is
saved in `config.ini` as `language = system|en|ru`. The `system` option uses
Russian on Russian system locales and English otherwise. Changes are sent to
already running editor and overlay processes.

Qt Linguist ID-based catalogs are stored in `translations/`. The command
reference is installed as `man cppcrosshair`; the Russian translation is
installed in the Russian man-page locale.

## Choosing the rendering backend

The default is \`auto\`: prefer native Wayland (\`wlr-layer-shell\`) in a Wayland
session, then fall back to X11/XWayland when available.

Force a backend when starting:

\`\`\`sh
cppcrosshair overlay start --backend wayland
cppcrosshair overlay start --backend x11
\`\`\`

To switch an already running overlay, use \`restart\`:

\`\`\`sh
cppcrosshair overlay restart --backend wayland
cppcrosshair overlay restart --backend x11
\`\`\`

The \`--backend\` option also accepts \`auto\`. An explicitly requested backend
does not fall back silently: Wayland requires \`WAYLAND_DISPLAY\` and a usable
\`wlr-layer-shell\` protocol; X11 requires \`DISPLAY\`. The active backend is
shown by \`cppcrosshair overlay status\`.

The option may also be used with \`show\` and \`toggle\` when those commands
need to start the overlay. If the overlay is already running with a different
explicit backend, the manager asks you to use \`restart\` instead of silently
switching it.

## Logs

Each component has one log file:

- \`$XDG_STATE_HOME/cppcrosshair/editor.log\`
- \`$XDG_STATE_HOME/cppcrosshair/overlay.log\`

If \`XDG_STATE_HOME\` is unset, logs are stored in
\`~/.local/state/cppcrosshair/\`.

Use \`cppcrosshair editor log\` or \`cppcrosshair overlay log\` to print the
current log. Add \`--follow\` (or \`-f\`) to show the last 10 lines and continue
printing new entries until Ctrl+C.

Every time a component is started as a new process, its log file is recreated
from scratch. There is no log rotation or previous-run archive.
