# CppCrosshair

CppCrosshair is a Linux pixel-art crosshair editor and transparent, click-through overlay.

## Build

Build dependencies:

- CMake 3.18 or newer
- C and C++17 compilers
- Qt 6 Core, Gui and Widgets
- Qt 6 LinguistTools (build-time translation tools)
- At least one overlay backend's development dependencies:
  - X11: X11, Xext, Xpm and Xrender
  - Wayland: Wayland client library and \`wayland-scanner\`

The project version is stored in the root \`VERSION\` file and is read by CMake.

Build and install with both backends (the default):

\`\`\`sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
sudo cmake --install build
\`\`\`

Build only the X11 backend:

\`\`\`sh
cmake -S . -B build-x11 \\
  -DCPPCROSSHAIR_ENABLE_X11=ON \\
  -DCPPCROSSHAIR_ENABLE_WAYLAND=OFF
cmake --build build-x11
\`\`\`

Build only the Wayland backend:

\`\`\`sh
cmake -S . -B build-wayland \\
  -DCPPCROSSHAIR_ENABLE_X11=OFF \\
  -DCPPCROSSHAIR_ENABLE_WAYLAND=ON
cmake --build build-wayland
\`\`\`

At least one backend must be enabled. CMake does not search for or link dependencies of a disabled backend, and the corresponding source files and Wayland protocol generation are omitted.

On Arch Linux, install the full build and runtime dependencies with:

\`\`\`sh
sudo pacman -S --needed base-devel cmake pkgconf qt6-base qt6-tools \\
  libx11 libxext libxpm libxrender wayland
\`\`\`

The vendored protocol XML files mean that \`wayland-protocols\` is not required.

## Run

Open the editor:

\`\`\`sh
cppcrosshair editor start
cppcrosshair editor switch
\`\`\`

Start the overlay and control its visibility:

\`\`\`sh
cppcrosshair overlay start
cppcrosshair overlay start --backend wayland
cppcrosshair overlay restart --backend x11
cppcrosshair overlay hide
cppcrosshair overlay show
cppcrosshair overlay toggle
cppcrosshair overlay switch
cppcrosshair overlay stop
\`\`\`

Use \`cppcrosshair --help\` for top-level commands, or
\`cppcrosshair editor --help\` and \`cppcrosshair overlay --help\` for
component-specific help.

By default the overlay selects a backend automatically: native Wayland through
\`wlr-layer-shell\` when available, otherwise X11/XWayland when \`DISPLAY\` is
available. Auto-selection only considers backends compiled into the binary.
You can force a backend with \`--backend auto|wayland|x11\` on
\`start\`, \`restart\`, \`show\` or \`toggle\`. An explicitly selected backend
never silently falls back to another one. Requesting a backend that was not
built into the package produces an immediate CLI error.

Use \`cppcrosshair overlay status\` to see the active backend.
The `switch` command starts a stopped component or stops a running one;
`overlay toggle` remains a visibility-only toggle.

## Logs

Print the current log or follow new entries with:

\`\`\`sh
cppcrosshair editor log
cppcrosshair editor log --follow
cppcrosshair overlay log
cppcrosshair overlay log -f
\`\`\`

A component's log is reset whenever a new process starts. Logs are stored in
\`$XDG_STATE_HOME/cppcrosshair/\`, or \`~/.local/state/cppcrosshair/\` when
\`XDG_STATE_HOME\` is unset.

## Language

Change the interface language from the CLI:

```sh
cppcrosshair language
cppcrosshair language ru
cppcrosshair language en
cppcrosshair language system
```

The editor offers the same selector in its Settings tab. The selected value is
stored in `config.ini` as `language = system|en|ru`. The `system` setting uses
Russian on Russian system locales and English otherwise. A change is also sent
to already running editor and overlay processes.

The ID-based Qt Linguist catalogs are maintained in `translations/`. Build
dependencies include Qt LinguistTools (`qt6-tools` on Arch Linux and
`qt6-tools-dev` on Debian 12).

The command reference is installed as `man cppcrosshair`; the Russian manual
is installed in the Russian man-page locale.

## Release builds

Maintainer-only release packaging tools are in \`dev-tools/\`. They use a
Debian 12 Docker image to build the application once, then create DEB, RPM and
Arch packages with nFPM and an AppImage with linuxdeploy. These tools do not
replace the normal CMake or PKGBUILD build instructions above.

See [dev-tools/README.md](dev-tools/README.md) for the release workflow.

## Documentation

The [project wiki](docs/wiki/index.md) explains the architecture, configuration
file, CLI and compositor integration.
