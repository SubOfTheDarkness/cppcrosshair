# CppCrosshair

CppCrosshair is a Linux pixel-art crosshair editor and a transparent, click-through screen overlay.

## What it does

Create a crosshair in the graphical editor, save it as an XPM image, and display it in the center of the screen. The overlay passes mouse input through to the windows underneath it.

## Features

- 32×32 pixel-art crosshair editor.
- Transparent overlay with mouse input pass-through.
- Native Wayland (`wlr-layer-shell`) and X11/XWayland rendering backends.
- CLI controls for starting, stopping and showing the overlay.
- Automatic backend selection, with an option to choose one explicitly.
- English and Russian interface translations.

## Releases

Published binary packages are available on the [GitHub Releases page](https://github.com/SubOfTheDarkness/cppcrosshair-qt/releases).

The latest published release is `v1.0.0` (August 2026), published under the historical package name `cppcrosshair-toolkit`. It predates the current `2.0.0` source tree. Build the current version from source using the instructions below.

## Build and installation

Clone the source repository and enter its directory before following the steps below:

```sh
git clone --branch develop https://github.com/SubOfTheDarkness/cppcrosshair-qt.git
cd cppcrosshair-qt
```

### 1. Install dependencies

The commands below install the compiler, CMake, Qt 6 development tools and dependencies for **both** overlay backends.

**Arch Linux and Arch-based distributions:**

```sh
sudo pacman -S --needed base-devel cmake pkgconf qt6-base qt6-tools libx11 libxext libxpm libxrender wayland
```

**Debian and Debian-based distributions:**

```sh
sudo apt update
sudo apt install build-essential cmake pkg-config qt6-base-dev qt6-tools-dev libx11-dev libxext-dev libxpm-dev libxrender-dev libwayland-dev libwayland-bin
```

**Fedora:**

```sh
sudo dnf install gcc gcc-c++ cmake make pkgconf-pkg-config qt6-qtbase-devel qt6-qttools-devel qt6-linguist libX11-devel libXext-devel libXpm-devel libXrender-devel wayland-devel
```

CMake 3.18 or newer and a C++17 compiler are required. The Wayland protocol XML files are included in the repository, so a separate `wayland-protocols` package is not needed.

### 2. Build

Run these commands from the repository root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

Both X11 and Wayland backends are enabled by default.

### 3. Install

Install the build system's staged files:

```sh
sudo cmake --install build
```

By default, CMake installs to `/usr/local`. To install to `/usr` instead, add `-DCMAKE_INSTALL_PREFIX=/usr` to the configure command in step 2, then build and install as usual.

### 4. Arch Linux: build and install with PKGBUILD

The repository includes a `PKGBUILD`. From the root of the source checkout, run:

```sh
makepkg -si
```

This builds the Arch package, installs any missing dependencies through pacman and installs the resulting package.

## Quick start

Launch the editor and draw a crosshair:

```sh
cppcrosshair editor start
```

Start the overlay:

```sh
cppcrosshair overlay start
```

Toggle its visibility or stop and start its process:

```sh
cppcrosshair overlay toggle
cppcrosshair overlay switch
```

Use `cppcrosshair --help`, `cppcrosshair editor --help` and `cppcrosshair overlay --help` for command reference.

The [full user guide](docs/wiki/user-guide.md) explains the editor, overlay controls and global keyboard shortcuts. The [project wiki](docs/wiki/index.md) contains detailed configuration, troubleshooting and technical documentation.

## AI-assisted development

CppCrosshair is a human-directed, AI-assisted project.

The project concept, design goals, behavior specification, and architectural decisions were defined by the project author. The implementation, including the C++ application, build system, translations, and documentation, was developed primarily with the assistance of OpenAI ChatGPT.
