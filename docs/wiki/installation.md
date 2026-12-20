# Installation and building

This guide takes you from installing the build dependencies to installing CppCrosshair. The commands below build both overlay backends.

## 1. Install dependencies

Choose the command for your distribution.

### Arch Linux and Arch-based distributions

```sh
sudo pacman -S --needed base-devel cmake pkgconf qt6-base qt6-tools libx11 libxext libxpm libxrender wayland
```

### Debian and Debian-based distributions

```sh
sudo apt update
sudo apt install build-essential cmake pkg-config qt6-base-dev qt6-tools-dev libx11-dev libxext-dev libxpm-dev libxrender-dev libwayland-dev libwayland-bin
```

### Fedora

```sh
sudo dnf install gcc gcc-c++ cmake make pkgconf-pkg-config qt6-qtbase-devel qt6-qttools-devel qt6-linguist libX11-devel libXext-devel libXpm-devel libXrender-devel wayland-devel
```

These dependency sets include the compiler, CMake, Qt 6 Core/Gui/Widgets, Qt LinguistTools, X11 development libraries and the Wayland client library with `wayland-scanner`.

CMake 3.18 or newer and a C++17 compiler are required. The Wayland protocol XML files are vendored in the repository, so you do not need to install `wayland-protocols`.

## 2. Build

Clone the repository and enter its directory if you have not already done so:

```sh
git clone --branch develop https://github.com/SubOfTheDarkness/cppcrosshair-qt.git
cd cppcrosshair-qt
```

Configure and build the application:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

Both overlay backends are enabled by default.

### Optional: build only one backend

For an X11-only build:

```sh
cmake -S . -B build-x11 -DCMAKE_BUILD_TYPE=Release -DCPPCROSSHAIR_ENABLE_X11=ON -DCPPCROSSHAIR_ENABLE_WAYLAND=OFF
cmake --build build-x11 --parallel
```

For a Wayland-only build:

```sh
cmake -S . -B build-wayland -DCMAKE_BUILD_TYPE=Release -DCPPCROSSHAIR_ENABLE_X11=OFF -DCPPCROSSHAIR_ENABLE_WAYLAND=ON
cmake --build build-wayland --parallel
```

At least one backend must be enabled. CMake skips the source files and dependency checks for a backend that is disabled.

## 3. Install

After a successful build, install the application:

```sh
sudo cmake --install build
```

CMake installs to `/usr/local` by default. To use `/usr`, add `-DCMAKE_INSTALL_PREFIX=/usr` to the configure command in step 2 before building.

The installed public command is `cppcrosshair`. The editor and overlay executables are installed as private components under `libexec/cppcrosshair`.

## 4. Arch Linux: build and install with PKGBUILD

Arch-based users can build and install a native package using the included `PKGBUILD` instead of running the generic CMake install step.

From the root of the repository checkout, run:

```sh
makepkg -si
```

The `-s` option installs missing dependencies through pacman; `-i` installs the package after it has been built.

## Runtime backend selection

When both backends are built, the overlay automatically prefers native Wayland with `wlr-layer-shell` and falls back to X11/XWayland when available. You can also choose a backend explicitly:

```sh
cppcrosshair overlay start --backend auto
cppcrosshair overlay start --backend wayland
cppcrosshair overlay start --backend x11
```

An explicitly requested backend does not silently fall back. See [Overlay backends](overlay-backends.md) for runtime requirements and details.
