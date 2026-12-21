# Troubleshooting

Start with the component status, then inspect its log. The CLI reports whether a component is running and, for the overlay, which backend is active.

## The command is not found

Check whether the executable is on your `PATH`.

Linux:

```sh
command -v cppcrosshair
```

Windows PowerShell:

```powershell
Get-Command cppcrosshair.exe
```

For a portable Windows build, run the command from the extracted `bin` directory or add that directory to `PATH`.

## The terminal UI does not open

The TUI requires interactive standard input and output. Run `cppcrosshair` from a terminal or Windows console. If it is launched without an interactive terminal, it prints CLI help instead.

Use **Up/Down** to navigate, **Enter** to select and **Q** to quit the menu. The menu uses terminal ANSI/virtual-terminal support; on Windows, use a modern Windows Terminal or console host.

## Check component status

```sh
cppcrosshair status
cppcrosshair editor status
cppcrosshair overlay status
```

The overlay status also reports the active backend and visibility.

## Read component logs

Print the current log:

```sh
cppcrosshair editor log
cppcrosshair overlay log
```

Follow new entries while reproducing a problem:

```sh
cppcrosshair editor log --follow
cppcrosshair overlay log --follow
```

The TUI also has separate live log viewers for both components. They show recent entries and follow new output; press **Esc** to return to the menu.

On Linux, logs are stored in `$XDG_STATE_HOME/cppcrosshair/`, or `~/.local/state/cppcrosshair/` when `XDG_STATE_HOME` is unset. On Windows, logs are stored in the application's Qt per-user state/data location. Each component's log is recreated when that component starts as a new process.

## The editor does not start

1. Run `cppcrosshair editor status`.
2. Read the editor log with `cppcrosshair editor log`.
3. Make sure a graphical desktop session is available.
4. For a portable Windows build, check that `cppcrosshair-editor.exe`, the Qt runtime DLLs and the Qt `platforms\qwindows.dll` plugin are present in the distribution directory.
5. If the manager cannot find the editor executable, make sure it is beside `cppcrosshair.exe` on Windows or installed under `libexec/cppcrosshair` on Linux.

## The overlay does not start

1. Run `cppcrosshair overlay status` and inspect `cppcrosshair overlay log`.
2. Check that the backend you requested is supported by this operating system and included in the build.
3. On Wayland, check `WAYLAND_DISPLAY` and whether the compositor advertises the `wlr-layer-shell` protocol.
4. On X11/XWayland, check that `DISPLAY` is set and points to a working display.
5. On Windows, use `auto` or `win32`; Linux backend names are not available in a Windows build.
6. If you explicitly selected a backend, retry with `--backend auto`.

Explicit backend requests are strict: the application does not silently switch to another backend. See [Overlay backends](overlay-backends.md).

## The overlay is running but not visible

Check `cppcrosshair overlay status`, then make it visible:

```sh
cppcrosshair overlay show
```

The `hide` command hides the overlay without stopping its process. The `toggle` command changes visibility; the `switch` command starts or stops the process.

On Windows, the current Win32 implementation positions the crosshair on the primary monitor. If you are checking another display, move the application/display arrangement so the primary monitor is the one you expect.

## The crosshair does not reflect recent edits

The overlay loads the XPM image and offsets when its process starts. Save the changes in the editor, then restart the overlay:

```sh
cppcrosshair overlay restart
```

## The Windows portable build cannot find Qt

A portable build must include the Qt runtime DLLs and platform plugins. If the editor or overlay fails to start with a Qt platform-plugin error, rerun `windeployqt` for the application executables and verify that `platforms\qwindows.dll` exists beside the deployed runtime.

See the Windows section of [Installation and building](installation.md) for the staging and deployment commands.

## The interface language is not what you expected

Check the configured and effective language:

```sh
cppcrosshair language
```

Choose `system`, `en` or `ru` explicitly when needed. The `system` setting uses Russian for Russian system locales and English otherwise. See [Configuration](configuration.md).

## More information

- [Installation and building](installation.md) — Linux and Windows build requirements and deployment.
- [User guide](user-guide.md) — terminal UI, editor workflow, overlay commands and shortcuts.
- [Configuration](configuration.md) — image path, offsets, backend preference and language.
- [Overlay backends](overlay-backends.md) — Wayland, X11/XWayland and native Win32 rendering.
- [Architecture](architecture.md) — process management, IPC, TUI and platform implementation.
