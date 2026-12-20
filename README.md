# CppCrosshair

CppCrosshair is a Linux pixel-art crosshair editor and a transparent, click-through screen overlay.

## What it does

Create or import a crosshair in the graphical editor, save it as an XPM image, and display it in the center of your screen. The overlay is transparent to mouse input, so it does not interfere with clicking or aiming.

## Features

- Pixel-art crosshair editor with XPM import and export.
- Transparent overlay with mouse input pass-through.
- Native Wayland ({tick}wlr-layer-shell{tick}) and X11/XWayland rendering backends.
- CLI controls for the editor and overlay.
- Automatic backend selection, with an option to choose one explicitly.
- English and Russian interface translations.

## Releases

Published binary packages are available on the [GitHub Releases page](https://github.com/SubOfTheDarkness/cppcrosshair-qt/releases).

The latest published release is {tick}v1.0.0{tick} (August 2026), published under the historical package name {tick}cppcrosshair-toolkit{tick}. It predates the current {tick}2.0.0{tick} source tree. For the current code, build from source using the instructions below.

## Build and installation

### Dependencies

A build with both overlay backends enabled requires:

- CMake 3.18 or newer and a C++17 compiler.
- Qt 6 Core, Gui, Widgets and LinguistTools.
- X11 development libraries: X11, Xext, Xpm and Xrender.
- Wayland client library and {tick}wayland-scanner{tick}.

At least one overlay backend must be enabled. The Wayland protocol XML files are included in the repository, so {tick}wayland-protocols{tick} is not required.

### Arch Linux

Install the dependencies:

```sh
sudo pacman -S --needed base-devel cmake pkgconf qt6-base qt6-tools \
  libx11 libxext libxpm libxrender wayland
```

Build and install the package using the included {tick}PKGBUILD{tick}:

```sh
git clone --branch develop https://github.com/SubOfTheDarkness/cppcrosshair-qt.git
cd cppcrosshair-qt
makepkg -si
```

### Other distributions: build with CMake

Install the equivalent development packages for your distribution, then run:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
sudo cmake --install build
```

The default build enables both backends. See the [installation and build guide](docs/wiki/installation.md) for single-backend builds and further details.

## Quick start

Launch the editor and create or import a crosshair:

```sh
cppcrosshair editor start
```

Start the overlay:

```sh
cppcrosshair overlay start
```

Toggle its visibility, check the selected backend, or restart it after changing the crosshair:

```sh
cppcrosshair overlay toggle
cppcrosshair overlay status
cppcrosshair overlay restart
```

Use {tick}cppcrosshair --help{tick}, {tick}cppcrosshair editor --help{tick} and {tick}cppcrosshair overlay --help{tick} for command reference.

The [full user guide](docs/wiki/user-guide.md) covers the editor, overlay controls and everyday workflows. Browse the [project wiki](docs/wiki/index.md) for configuration, compositor integration, troubleshooting and technical documentation.

## AI-assisted development

CppCrosshair is a human-directed, AI-assisted project.

The project concept, design goals, behavior specification, and architectural decisions were defined by the project author. The implementation, including the C++ application, build system, translations, and documentation, was developed primarily with the assistance of OpenAI ChatGPT.
