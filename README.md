# CppCrosshair

CppCrosshair is a Linux pixel-art crosshair editor and transparent, click-through overlay.

## Build

Build dependencies:

- CMake 3.18 or newer
- C and C++17 compilers
- Qt 6 Core, Gui and Widgets
- X11, Xext and Xpm development files
- Wayland client library and `wayland-scanner`

Build and install:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
sudo cmake --install build
```

On Arch Linux, install the build and runtime dependencies with:

```sh
sudo pacman -S --needed base-devel cmake pkgconf qt6-base libx11 libxext libxpm wayland
```

The vendored protocol XML files mean that `wayland-protocols` is not required.

## Run

Open the editor:

```sh
cppcrosshair editor start
```

Start the overlay and control its visibility:

```sh
cppcrosshair overlay start
cppcrosshair overlay start --backend wayland
cppcrosshair overlay restart --backend x11
cppcrosshair overlay hide
cppcrosshair overlay show
cppcrosshair overlay toggle
cppcrosshair overlay stop
```

See `cppcrosshair help` for the complete command list.

By default the overlay selects a backend automatically: native Wayland through
`wlr-layer-shell` when available, otherwise X11/XWayland when `DISPLAY` is
available. You can force a backend with `--backend auto|wayland|x11` on
`start`, `restart`, `show` or `toggle`. An explicitly selected backend
never silently falls back to another one. Use `cppcrosshair overlay status`
to see the active backend.

## Documentation

The [project wiki](docs/wiki/index.md) explains the architecture, configuration
file, CLI and compositor integration.
