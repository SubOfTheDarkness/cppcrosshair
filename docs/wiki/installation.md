# Installation and building

CppCrosshair supports Linux and Windows. The application consists of the CLI/TUI manager, a Qt 6 graphical editor and a platform-specific overlay process.

## Linux

The Linux build can include the X11 backend, the Wayland backend, or both. The commands below enable both by default.

### 1. Install dependencies

Choose the command for your distribution.

#### Arch-based distributions

```sh
sudo pacman -S --needed base-devel cmake pkgconf qt6-base qt6-tools libx11 libxext libxpm libxrender wayland
```

#### Debian-based distributions

```sh
sudo apt update
sudo apt install build-essential cmake pkg-config qt6-base-dev qt6-tools-dev libx11-dev libxext-dev libxpm-dev libxrender-dev libwayland-dev libwayland-bin
```

#### Fedora

```sh
sudo dnf install gcc gcc-c++ cmake make pkgconf-pkg-config qt6-qtbase-devel qt6-qttools-devel qt6-linguist libX11-devel libXext-devel libXpm-devel libXrender-devel wayland-devel
```

These dependency sets provide a C++17 compiler, CMake, Qt 6 Core/Gui/Widgets/Network and LinguistTools, plus the development libraries for both Linux overlay backends. CMake 3.18 or newer is required.

### 2. Clone and build

```sh
git clone https://github.com/SubOfTheDarkness/cppcrosshair-qt.git
cd cppcrosshair-qt

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

Both X11 and Wayland backends are enabled by default.

#### Optional: build only one backend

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

At least one backend must be enabled. CMake skips source files and dependency checks for a disabled backend.

### 3. Install

```sh
sudo cmake --install build
```

CMake installs to `/usr/local` by default. The public `cppcrosshair` command is installed in `bin`; the editor and overlay executables are installed as private components under `libexec/cppcrosshair`.

### 4. Arch Linux: build with PKGBUILD

Arch-based users can build and install a native package using the included `PKGBUILD`. From the repository root:

```sh
makepkg -si
```

The `-s` option installs missing dependencies through pacman and `-i` installs the resulting package.

## Windows

Windows uses the native Win32 overlay backend. The Windows build does not require X11 or Wayland libraries.

### Requirements

- 64-bit Windows.
- Visual Studio 2022 with the MSVC C++ x64 toolchain.
- CMake 3.18 or newer.
- Qt 6 for MSVC 2022 x64, including the Core, Gui, Widgets, Network and LinguistTools components. The project's Windows CI currently builds with Qt 6.8.3.

### Configure and compile

Open a Developer PowerShell for Visual Studio 2022 (x64), make sure CMake and Qt are available, and configure the project. Adjust the Qt path to match your installation:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH="C:\Qt\6.8.3\msvc2022_64" -DCPPCROSSHAIR_ENABLE_WIN32=ON
cmake --build build --config Release --parallel
```

The Windows configuration enables Win32 and disables the Linux-only X11 and Wayland backends. The build produces three executables: `cppcrosshair.exe`, `cppcrosshair-editor.exe` and `cppcrosshair-overlay.exe`.

### Stage a portable build

Install the build into a staging directory:

```powershell
cmake --install build --config Release --prefix "$PWD\dist\windows"
```

The three executables are installed together in `dist\windows\bin`. To make the directory portable, deploy the Qt runtime and plugins for each executable:

```powershell
$bin = "$PWD\dist\windows\bin"
windeployqt --release --compiler-runtime --dir $bin "$bin\cppcrosshair.exe"
windeployqt --release --compiler-runtime --dir $bin "$bin\cppcrosshair-editor.exe"
windeployqt --release --compiler-runtime --dir $bin "$bin\cppcrosshair-overlay.exe"
```

The staged `bin` directory should contain the Qt runtime DLLs and the `platforms\qwindows.dll` plugin in addition to the application executables. Zip the contents of the staging directory to distribute the portable build. No installer is produced by this procedure.

### Automated Windows build

The repository's Windows workflow builds x64 Release binaries with Visual Studio 2022 and Qt 6.8.3, stages the installation, deploys Qt runtime dependencies, runs CLI version/backend smoke checks and creates `CppCrosshair-windows-x64.zip`. The workflow uploads that ZIP as a temporary Actions artifact. It is triggered by version tags matching `v*`; it does not itself publish a GitHub Release.

## Runtime backend selection

The available backend depends on the operating system:

- Linux: `auto`, `wayland`, `x11` (only backends enabled at build time are available).
- Windows: `auto`, `win32`.

On Linux, `auto` prefers Wayland with `wlr-layer-shell` and falls back to X11/XWayland when available. On Windows, `auto` selects Win32. Explicit backend selection is strict; it does not silently switch to another backend.

See [Overlay backends](overlay-backends.md) for platform behavior and requirements.
