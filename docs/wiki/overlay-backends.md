# Overlay backends

CppCrosshair supports two rendering backends for the on-screen overlay: native Wayland and X11/XWayland.

## Automatic selection

The default backend is `auto`. In a Wayland session, CppCrosshair first tries native Wayland using the compositor's `wlr-layer-shell` protocol. If that protocol is unavailable and an X11 display is available, it can use X11/XWayland instead.

Automatic selection only considers backends that were compiled into the installed binary.

## Choose a backend explicitly

Use `--backend` with `start`, `restart`, `show` or `toggle`:

```sh
cppcrosshair overlay start --backend auto
cppcrosshair overlay start --backend wayland
cppcrosshair overlay start --backend x11
```

To change the backend of an already running overlay, restart it:

```sh
cppcrosshair overlay restart --backend wayland
cppcrosshair overlay restart --backend x11
```

An explicit backend request is strict. If that backend was not compiled into the package or is unavailable in the current session, startup fails instead of silently falling back to another backend.

## Runtime requirements

| Backend | Runtime requirement |
| --- | --- |
| Wayland | A Wayland session (`WAYLAND_DISPLAY`) and a compositor that advertises a usable `wlr-layer-shell` protocol. |
| X11 / XWayland | A usable X11 display (`DISPLAY`). |

The active backend is reported by:

```sh
cppcrosshair overlay status
```

## Build-time options

Both backends are enabled by default. A build may disable either one:

- `CPPCROSSHAIR_ENABLE_X11=OFF` disables the X11 backend.
- `CPPCROSSHAIR_ENABLE_WAYLAND=OFF` disables the Wayland backend.

At least one backend must remain enabled. The dependencies for both backends are listed in [Installation and building](installation.md). When a backend is disabled, CMake skips its source files and its dependency checks.
