# Architecture

CppCrosshair has one public entry point and two private long-running components.

## Process layout

- `cppcrosshair` is the public CLI and process manager.
- `cppcrosshair-editor` is the Qt 6 editor.
- `cppcrosshair-overlay` draws the overlay. It selects a rendering backend at
  startup; the user does not choose a separate build.

The manager locates the private executables beside itself in a build tree, or
under `libexec/cppcrosshair` after installation. Users and desktop integrations
should call only `cppcrosshair`, not the private executable names.

## IPC and process lifetime

The manager starts components on demand and communicates with each through a
per-user Unix-domain socket:

- `$XDG_RUNTIME_DIR/cppcrosshair/editor.sock`
- `$XDG_RUNTIME_DIR/cppcrosshair/overlay.sock`

When `XDG_RUNTIME_DIR` is unset, the IPC helper uses a private
`/tmp/cppcrosshair-<uid>` directory. Lock files use `flock`, so a second
component instance does not start. The runtime directory and socket permissions
are restricted to the current user.

The manager writes component logs to
`$XDG_STATE_HOME/cppcrosshair`, or to `~/.local/state/cppcrosshair` when
`XDG_STATE_HOME` is unset.

## Overlay backends

Backend selection is controlled by `cppcrosshair overlay start --backend
auto|wayland|x11`. The default `auto` prefers native Wayland in a Wayland
session and falls back to X11/XWayland when possible. Explicit `wayland` and
`x11` selections are strict: startup fails if the requested backend is not
available, rather than silently switching.

In a Wayland session, the native backend uses the compositor's
`wlr-layer-shell` protocol. It creates a transparent overlay-layer surface for
each output, sets an empty input region so pointer events pass through, and
draws the configured crosshair at each output's center.

In `auto` mode, if the compositor does not advertise layer-shell and an X11
display is available, the process falls back to the X11 backend. The X11 backend uses an
override-redirect window, the Shape extension and an empty input region. This
also covers XWayland sessions.

A pure X11 session uses the X11 backend directly. The user-facing CLI remains
the same in all cases.
