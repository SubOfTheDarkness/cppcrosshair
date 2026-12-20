# Installation and building

This page covers building CppCrosshair from source. For a short overview and the Arch Linux quick path, see the repository [README](../../README.md).

## Build requirements

The project uses CMake and C++17. Required Qt 6 components are Core, Gui, Widgets and LinguistTools.

At least one overlay backend must be enabled:

| Backend | Build dependencies |
| --- | --- |
| X11 / XWayland | X11, Xext, Xpm and Xrender development libraries |
| Wayland | Wayland client development library and {tick}wayland-scanner{tick} |

CMake 3.18 or newer is required. The repository includes the protocol XML definitions used by the Wayland backend; a separate {tick}wayland-protocols{tick} package is not needed.

## Arch Linux dependencies

Install the toolchain and dependencies for both backends:

```sh
sudo pacman -S --needed base-devel cmake pkgconf qt6-base qt6-tools \
  libx11 libxext libxpm libxrender wayland
```

## Build and install with CMake

From the repository root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
sudo cmake --install build
```

The default configuration enables both X11 and Wayland and installs under {tick}/usr/local{tick} unless {tick}CMAKE_INSTALL_PREFIX{tick} is specified.

## Build one backend only

To build the X11 backend without Wayland:

```sh
cmake -S . -B build-x11 \
  -DCMAKE_BUILD_TYPE=Release \
  -DCPPCROSSHAIR_ENABLE_X11=ON \
  -DCPPCROSSHAIR_ENABLE_WAYLAND=OFF
cmake --build build-x11 --parallel
```

To build the Wayland backend without X11:

```sh
cmake -S . -B build-wayland \
  -DCMAKE_BUILD_TYPE=Release \
  -DCPPCROSSHAIR_ENABLE_X11=OFF \
  -DCPPCROSSHAIR_ENABLE_WAYLAND=ON
cmake --build build-wayland --parallel
```

At least one option must remain enabled. CMake does not search for or link the dependencies of a disabled backend, and it omits that backend's source files.

## Build an Arch package with PKGBUILD

The repository includes a {tick}PKGBUILD{tick}. From a clean checkout of the desired branch or tag:

```sh
makepkg -si
```

{tick}-s{tick} installs missing dependencies through pacman and {tick}-i{tick} installs the resulting package. Do not use makepkg's clean-source option for this repository: its source directory is also named {tick}src{tick}.

## Choose a backend at runtime

A build can contain both backends. The overlay chooses one automatically by default, or you can request one explicitly:

```sh
cppcrosshair overlay start --backend auto
cppcrosshair overlay start --backend wayland
cppcrosshair overlay start --backend x11
```

See [Overlay backends](overlay-backends.md) for runtime requirements and fallback behavior.
