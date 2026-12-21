# Overlay backends

The overlay is rendered by a platform-specific backend. Linux builds support native Wayland and X11/XWayland; Windows builds use a native Win32 implementation. The backend is selected when the overlay process starts.

## Backend availability

| Operating system | Available choices |
| --- | --- |
| Linux | `auto`, `wayland`, `x11` (depending on build options) |
| Windows | `auto`, `win32` |

The terminal UI only lists backends compiled into the current build.

## Linux: Wayland

The Wayland backend uses the compositor's `wlr-layer-shell` protocol to create a transparent surface in the overlay layer. It creates a surface for each output and uses an empty input region so pointer events pass through to windows below.

Runtime requirements:

- A Wayland session with `WAYLAND_DISPLAY` set.
- A compositor that advertises a usable `wlr-layer-shell` protocol.

If the compositor does not provide the required protocol, an explicit Wayland request fails.

## Linux: X11 and XWayland

The X11 backend creates an override-redirect window and uses the X Shape extension to make the crosshair transparent to pointer input. It uses an empty input region and can run in a native X11 session or through XWayland.

Runtime requirement: a usable X11 display, identified by `DISPLAY`.

## Windows: native Win32

The Windows backend does not use X11, Wayland or a compatibility layer. It creates a native Win32 popup window with the layered-window style and per-pixel alpha blending. The crosshair image is converted to a premultiplied-alpha image and uploaded through a 32-bit DIB section; Win32's `UpdateLayeredWindow` displays it with transparency.

The window is configured to:

- Stay above normal windows (`HWND_TOPMOST`).
- Avoid activation and keyboard focus (`WS_EX_NOACTIVATE` and `SWP_NOACTIVATE`).
- Pass mouse hit-testing through (`WS_EX_TRANSPARENT` and `HTTRANSPARENT`).
- Remain a tool window rather than a normal taskbar window (`WS_EX_TOOLWINDOW`).
- Use a popup window without a normal frame (`WS_POPUP`).

The crosshair is centered on the primary monitor and adjusted by the configured offsets. The backend responds to display and DPI change messages by recalculating its position. The application enables per-monitor DPI awareness V2 before creating the overlay.

The current implementation positions the crosshair on the primary monitor; it does not create a separate crosshair on every Windows display.

## Automatic selection

The default backend is `auto`.

- On Windows, `auto` selects the native Win32 backend.
- On Linux, `auto` tries Wayland when a Wayland session is available. If layer-shell cannot be used and an X11 display is available, it falls back to X11/XWayland. If no suitable display/backend is available, startup fails.

Automatic selection only considers backends compiled into the executable.

## Choose a backend explicitly

Linux examples:

```sh
cppcrosshair overlay start --backend auto
cppcrosshair overlay start --backend wayland
cppcrosshair overlay start --backend x11
cppcrosshair overlay restart --backend wayland
```

Windows examples:

```powershell
cppcrosshair.exe overlay start --backend auto
cppcrosshair.exe overlay start --backend win32
cppcrosshair.exe overlay restart --backend win32
```

An explicit backend request is strict. If the backend is not part of the build or is unavailable in the current session, startup fails rather than silently selecting a different backend.

The active backend is reported by:

```sh
cppcrosshair overlay status
```

## Build-time options

Linux builds enable both backends by default. They can be controlled independently:

- `CPPCROSSHAIR_ENABLE_X11=OFF` disables X11.
- `CPPCROSSHAIR_ENABLE_WAYLAND=OFF` disables Wayland.

At least one Linux backend must remain enabled. CMake skips source files and dependency checks for a disabled backend.

On Windows, `CPPCROSSHAIR_ENABLE_WIN32` is enabled by default and is required. The Windows build does not compile the Linux overlay backends.

See [Installation and building](installation.md) for dependency and build instructions.
