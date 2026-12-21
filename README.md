# CppCrosshair

CppCrosshair is a pixel-art crosshair editor and a transparent, click-through screen overlay for Linux and Windows.

## What it does

Create a crosshair in the graphical editor, save it as an XPM image, and display it in the center of the screen. The overlay passes mouse input through to the windows underneath it.

## Features

- 32×32 pixel-art crosshair editor.
- Transparent overlay with mouse input pass-through.
- Native Wayland and X11/XWayland rendering backends on Linux.
- Native Win32 overlay backend on Windows.
- Interactive terminal UI for managing the overlay and editor, selecting the overlay backend, and viewing live logs.
- CLI controls for starting, stopping and showing the overlay.
- Automatic backend selection, with an option to choose one explicitly.

## Releases

Published binary packages are available on the [GitHub Releases page](https://github.com/SubOfTheDarkness/cppcrosshair-qt/releases).

## Build and installation

### Linux

Clone the source repository and enter its directory before following the steps below:

```sh
git clone https://github.com/SubOfTheDarkness/cppcrosshair-qt.git
cd cppcrosshair-qt
```

#### 1. Install dependencies

The commands below install the compiler, CMake, Qt 6 development tools and dependencies for **both** Linux overlay backends.

**Arch-based distributions:**

```sh
sudo pacman -S --needed base-devel cmake pkgconf qt6-base qt6-tools libx11 libxext libxpm libxrender wayland
```

**Debian-based distributions:**

```sh
sudo apt update
sudo apt install build-essential cmake pkg-config qt6-base-dev qt6-tools-dev libx11-dev libxext-dev libxpm-dev libxrender-dev libwayland-dev libwayland-bin
```

**Fedora:**

```sh
sudo dnf install gcc gcc-c++ cmake make pkgconf-pkg-config qt6-qtbase-devel qt6-qttools-devel qt6-linguist libX11-devel libXext-devel libXpm-devel libXrender-devel wayland-devel
```

CMake 3.18 or newer and a C++17 compiler are required.

#### 2. Build

Run these commands from the repository root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

Both X11 and Wayland backends are enabled by default.

#### 3. Install

Install the build system's staged files:

```sh
sudo cmake --install build
```

#### 4. Arch Linux: build and install with PKGBUILD

The repository includes a `PKGBUILD`. From the root of the source checkout, run:

```sh
makepkg -si
```

This builds the Arch package, installs any missing dependencies through pacman and installs the resulting package.

### Windows

Windows builds use the native Win32 overlay backend and Qt 6. See the [installation guide](https://github.com/SubOfTheDarkness/cppcrosshair-qt/wiki/installation) in the project Wiki for platform-specific build and setup instructions.

## Quick start

Run `cppcrosshair` without arguments to open the interactive terminal menu. Use the arrow keys and Enter to manage the overlay and editor, choose the overlay backend, and follow component logs. The menu displays the next available action (for example, **Show** or **Hide**) and the current component status separately. Press `Q` to leave the menu; running components are left untouched. The command-line interface remains available when arguments are supplied.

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

The project documentation is hosted in the [GitHub Wiki](https://github.com/SubOfTheDarkness/cppcrosshair-qt/wiki): [user guide](https://github.com/SubOfTheDarkness/cppcrosshair-qt/wiki/user-guide), [installation](https://github.com/SubOfTheDarkness/cppcrosshair-qt/wiki/installation), [configuration](https://github.com/SubOfTheDarkness/cppcrosshair-qt/wiki/configuration), [overlay backends](https://github.com/SubOfTheDarkness/cppcrosshair-qt/wiki/overlay-backends), [troubleshooting](https://github.com/SubOfTheDarkness/cppcrosshair-qt/wiki/troubleshooting) and [architecture](https://github.com/SubOfTheDarkness/cppcrosshair-qt/wiki/architecture).

## AI-assisted development

CppCrosshair is a human-directed, AI-assisted project.

The project concept, design goals, behavior specification, and architectural decisions were defined by the project author. The implementation, including the C++ application, build system, translations, and documentation, was developed primarily with the assistance of OpenAI ChatGPT.
