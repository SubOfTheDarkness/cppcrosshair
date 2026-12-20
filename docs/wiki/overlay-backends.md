# Overlay backends

CppCrosshair supports two overlay rendering backends: native Wayland and X11/XWayland.

## Automatic selection

The default is `auto`. In a Wayland session, the overlay prefers native Wayland using the `wlr-layer-shell` protocol. If layer-shell is unavailable and an X11 display is available, it can use X11/XWayland instead.

Automatic selection only considers backends compiled into the installed binary.

## Select a backend explicitly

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

An explicit backend request is strict and never silently falls back to another backend. If that backend was not compiled into the package or is unavailable in the current session, startup fails with an error. If the running overlay uses a different explicit backend, use `restart` to switch it.

## Runtime requirements

| Backend | Runtime requirement |
| --- | --- |
| Wayland | `WAYLAND_DISPLAY` and a compositor that advertises a usable `wlr-layer-shell` protocol. |
| X11 / XWayland | A usable `DISPLAY`. |

The active backend is reported by:

```sh
cppcrosshair overlay status
```

## Build-time options

Both backends are enabled by default. A build may disable either one:

- `CPPCROSSHAIR_ENABLE_X11=OFF` disables X11.
- `CPPCROSSHAIR_ENABLE_WAYLAND=OFF` disables Wayland.

At least one backend must remain enabled. See [Installation and building](installation.md) for CMake examples.
