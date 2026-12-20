# CppCrosshair

CppCrosshair is a Linux pixel-art crosshair editor and transparent, click-through overlay.

## Build

Build dependencies:

- CMake 3.16 or newer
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

On Arch Linux, install `qt6-base`, `libx11`, `libxext`, `libxpm` and
`wayland`. The build also needs `cmake` and `pkgconf`.

## Run

Open the editor:

```sh
cppcrosshair editor start
```

Start the overlay and control its visibility:

```sh
cppcrosshair overlay start
cppcrosshair overlay hide
cppcrosshair overlay show
cppcrosshair overlay toggle
cppcrosshair overlay stop
```

See `cppcrosshair help` for the complete command list.

The overlay automatically selects a backend: native Wayland through
`wlr-layer-shell` when available, otherwise X11/XWayland when `DISPLAY` is
available. Wayland sessions without `wlr-layer-shell` need an XWayland display
for the fallback backend.

## Documentation

The [project wiki](docs/wiki/index.md) explains the architecture, configuration
file, CLI and compositor integration.
