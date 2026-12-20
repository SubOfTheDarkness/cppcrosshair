# CppCrosshair

CppCrosshair is a Linux pixel-art crosshair editor and overlay manager.

The public interface is a single command: \`cppcrosshair\`. The editor and
overlay are private components started and controlled by that manager through
per-user Unix-domain sockets under \`$XDG_RUNTIME_DIR/cppcrosshair\`.

## Commands

\`\`\`sh
cppcrosshair help
cppcrosshair status

cppcrosshair editor start
cppcrosshair editor stop
cppcrosshair editor restart
cppcrosshair editor status

cppcrosshair overlay start
cppcrosshair overlay stop
cppcrosshair overlay restart
cppcrosshair overlay show
cppcrosshair overlay hide
cppcrosshair overlay toggle
cppcrosshair overlay status
\`\`\`

The editor and overlay executables are installed in libexec and are not intended
to be called directly. Desktop launchers, Plasma controls and compositor
keybindings should invoke the public \`cppcrosshair\` command.

For Niri, for example:

\`\`\`kdl
Mod+Shift+C { spawn "cppcrosshair" "overlay" "toggle"; }
\`\`\`

## Components

- \`cppcrosshair\`: public CLI and process manager.
- \`cppcrosshair-editor\`: private Qt 6 pixel-art editor.
- \`cppcrosshair-overlay\`: private overlay process.
- \`plasma-widget/\`: optional KDE Plasma 6 controller; it talks to the manager
  instead of spawning or killing component processes itself.

## Configuration

Existing configuration is kept in \`~/.config/cppcrosshair/config.ini\` and the
crosshair image remains \`~/.config/cppcrosshair/crosshair.xpm\`. The legacy
\`hotkey\` option is ignored: global shortcuts belong to the compositor or
desktop environment.

Runtime sockets and lock files are stored in
\`$XDG_RUNTIME_DIR/cppcrosshair\`. Component logs are written to
\`$XDG_STATE_HOME/cppcrosshair\` (or \`~/.local/state/cppcrosshair\`).

## Build

Requirements: C++17 compiler, CMake 3.16+, Qt 6 Core/Gui/Widgets, X11,
Xext and Xpm development files.

\`\`\`sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
sudo cmake --install build
\`\`\`

Optional Plasma 6 widget:

\`\`\`sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_PLASMA_WIDGET=ON
cmake --build build
\`\`\`

The overlay backend in this development stage is still X11/XWayland. Native
Wayland rendering is a separate backend implementation and is not claimed to
be available yet.
