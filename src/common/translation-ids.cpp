#include <QCoreApplication>

// This file is the extraction source for the ID-based Qt Linguist catalogue.
// Keep the IDs stable; update both cppcrosshair_en.ts and cppcrosshair_ru.ts.
void cppcrosshairTranslationCatalogAnchors() {
    //% "Crosshair Editor"
    (void)qtTrId("editor.window.title");
    //% "Editor"
    (void)qtTrId("editor.tab.editor");
    //% "Light Blue"
    (void)qtTrId("editor.palette.light_blue");
    //% "Dark Green"
    (void)qtTrId("editor.palette.dark_green");
    //% "Red"
    (void)qtTrId("editor.palette.red");
    //% "Eraser"
    (void)qtTrId("editor.palette.eraser");
    //% "White"
    (void)qtTrId("editor.palette.white");
    //% "Yellow"
    (void)qtTrId("editor.palette.yellow");
    //% "Magenta"
    (void)qtTrId("editor.palette.magenta");
    //% "Black"
    (void)qtTrId("editor.palette.black");
    //% "Green"
    (void)qtTrId("editor.palette.green");
    //% "Orange"
    (void)qtTrId("editor.palette.orange");
    //% "Blue"
    (void)qtTrId("editor.palette.blue");
    //% "X Offset:"
    (void)qtTrId("editor.offset.x");
    //% "Y Offset:"
    (void)qtTrId("editor.offset.y");
    //% "Toggle hotkey:"
    (void)qtTrId("editor.hotkey.toggle");
    //% "Cancel"
    (void)qtTrId("editor.button.cancel");
    //% "Clear All"
    (void)qtTrId("editor.button.clear");
    //% "Save"
    (void)qtTrId("editor.button.save");
    //% "Overlay Controller"
    (void)qtTrId("editor.tab.controller");
    //% "Start"
    (void)qtTrId("editor.button.start");
    //% "Settings"
    (void)qtTrId("editor.tab.settings");
    //% "About"
    (void)qtTrId("editor.button.about");
    //% "Language:"
    (void)qtTrId("editor.language.label");
    //% "System default"
    (void)qtTrId("editor.language.system");
    //% "English"
    (void)qtTrId("editor.language.en");
    //% "Русский"
    (void)qtTrId("editor.language.ru");
    //% "%1 (32x32) - v%2"
    (void)qtTrId("editor.window.title_version");
    //% "Error"
    (void)qtTrId("editor.error.title");
    //% "Cannot create the configuration directory."
    (void)qtTrId("editor.error.config_directory");
    //% "Cannot create crosshair.xpm."
    (void)qtTrId("editor.error.crosshair_file");
    //% "Warning"
    (void)qtTrId("editor.warning.title");
    //% "Crosshair saved, but config.ini could not be updated."
    (void)qtTrId("editor.warning.config_saved_partial");
    //% "Success"
    (void)qtTrId("editor.success.title");
    //% "Configuration successfully saved!"
    (void)qtTrId("editor.success.saved");
    //% "Could not save the selected language."
    (void)qtTrId("editor.error.language_save");
    //% "Cross-platform pixel-art crosshair editor for CppCrosshair."
    (void)qtTrId("editor.about.description");
    //% "Unknown Application"
    (void)qtTrId("about.unknown_application");
    //% "user"
    (void)qtTrId("about.default_user");
    //% "linux"
    (void)qtTrId("about.default_host");
    //% "in"
    (void)qtTrId("about.prompt.in");
    //% "took"
    (void)qtTrId("about.prompt.took");
    //% "APPLICATION:"
    (void)qtTrId("about.label.application");
    //% "VERSION:"
    (void)qtTrId("about.label.version");
    //% "DEVELOPER:"
    (void)qtTrId("about.label.developer");
    //% "DESCRIPTION:"
    (void)qtTrId("about.label.description");
    //% "[LICENSE NOTICE]"
    (void)qtTrId("about.license_notice");
    //% "This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.<br><br>This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details."
    (void)qtTrId("about.license_text");
    //% "exit"
    (void)qtTrId("about.close");
    //% "CppCrosshair %1\n\nUsage: cppcrosshair <command> [arguments]\n\nCommands:\n  status                 Show editor and overlay status\n  version                Show application version\n  editor <command>       Manage the editor\n  overlay <command>      Manage the overlay\n  language [system|en|ru]  Get or set the interface language\n  help [editor|overlay]  Show command help\n\nRun without arguments to open the interactive menu. Run 'cppcrosshair editor --help' or 'cppcrosshair overlay --help' for component commands."
    (void)qtTrId("cli.help.root");
    //% "Compiled overlay backends:"
    (void)qtTrId("cli.help.compiled_backends");
    //% "Usage: cppcrosshair editor <command>\n\nCommands:\n  start       Start the editor or raise its existing window\n  stop        Stop the editor\n  restart     Restart the editor\n  status      Show editor status\n  switch      Toggle editor start/stop\n  log         Print the editor log\n  log -f      Follow new log entries\n\nOptions:\n  -h, --help  Show this help\n\nLog help: 'cppcrosshair editor log --help'."
    (void)qtTrId("cli.help.editor");
    //% "Usage: cppcrosshair overlay <command> [options]\n\nCommands:\n  start       Start the overlay\n  stop        Stop the overlay\n  restart     Restart the overlay\n  status      Show overlay status and active backend\n  show        Show the overlay, starting it if needed\n  hide        Hide the overlay\n  toggle      Toggle overlay visibility\n  switch      Toggle overlay start/stop\n  log         Print the overlay log\n  log -f      Follow new log entries\n\nOptions for start, restart, show and toggle:\n  --backend auto|wayland|x11  Select rendering backend\n  -h, --help                  Show this help\n\nThe default backend is auto: use the native backend available on this platform.\nAn explicitly selected backend does not silently fall back.\nLog help: 'cppcrosshair overlay log --help'."
    (void)qtTrId("cli.help.overlay");
    //% "Usage: cppcrosshair %1 log [--follow|-f]\n\nWithout options, print the complete current log.\nWith --follow or -f, print the last 10 lines and wait for new entries.\nStop following with Ctrl+C."
    (void)qtTrId("cli.help.log");
    //% "Language setting: %1 (currently using %2)."
    (void)qtTrId("cli.language.current");
    //% "system (automatic)"
    (void)qtTrId("cli.language.system");
    //% "English"
    (void)qtTrId("cli.language.english");
    //% "Русский"
    (void)qtTrId("cli.language.russian");
    //% "Language set to %1."
    (void)qtTrId("cli.language.updated");
    //% "Unknown language '%1'. Choose system, en or ru."
    (void)qtTrId("cli.language.invalid");
    //% "Could not save the language setting."
    (void)qtTrId("cli.language.save_failed");
    //% "Usage: cppcrosshair language [system|en|ru]\nWithout an argument, show the current language setting."
    (void)qtTrId("cli.language.usage");
    //% "Cannot locate the internal %1 executable."
    (void)qtTrId("cli.error.cannot_locate_component");
    //% "Cannot start component: %1"
    (void)qtTrId("cli.error.cannot_start_component");
    //% "Overlay is already running with a different backend. Use 'cppcrosshair overlay restart --backend %1' to switch it."
    (void)qtTrId("cli.error.overlay_backend_mismatch");
    //% "The %1 did not become ready. See %2 for details."
    (void)qtTrId("cli.error.component_not_ready");
    //% "The %1 rejected the stop request: %2"
    (void)qtTrId("cli.error.stop_rejected");
    //% "The %1 did not stop within the timeout."
    (void)qtTrId("cli.error.did_not_stop");
    //% "%1: %2"
    (void)qtTrId("cli.status.running");
    //% "running"
    (void)qtTrId("cli.status.active");
    //% "Overlay is visible."
    (void)qtTrId("cli.overlay.visible");
    //% "Overlay is hidden."
    (void)qtTrId("cli.overlay.hidden");
    //% "Cannot remove old log %1: %2"
    (void)qtTrId("cli.log.remove_failed");
    //% "Cannot open log %1: %2"
    (void)qtTrId("cli.log.create_failed");
    //% "%1: stopped"
    (void)qtTrId("cli.status.stopped");
    //% "No %1 log file exists at %2."
    (void)qtTrId("cli.log.missing");
    //% "Failed while reading log file: %1"
    (void)qtTrId("cli.log.read_failed");
    //% "Cannot follow log: inotify_init1 failed: %1"
    (void)qtTrId("cli.log.follow_init_failed");
    //% "Cannot watch log directory %1: %2"
    (void)qtTrId("cli.log.watch_directory_failed");
    //% "Cannot inspect log file %1: %2"
    (void)qtTrId("cli.log.inspect_failed");
    //% "Cannot open log file %1: %2"
    (void)qtTrId("cli.log.open_failed");
    //% "Waiting for log file %1 (Ctrl+C to stop)."
    (void)qtTrId("cli.log.waiting");
    //% "Error while waiting for log updates: %1"
    (void)qtTrId("cli.log.wait_error");
    //% "Error while reading log notifications: %1"
    (void)qtTrId("cli.log.notification_error");
    //% "Unexpected argument next to log help."
    (void)qtTrId("cli.log.help_unexpected");
    //% "Log follow mode was specified more than once."
    (void)qtTrId("cli.log.follow_duplicate");
    //% "Run '%1' for usage."
    (void)qtTrId("cli.help.usage");
    //% "Run '%1' to see available commands."
    (void)qtTrId("cli.help.commands");
    //% "Run '%1' for log usage."
    (void)qtTrId("cli.help.log_usage");
    //% "Unknown log option: '%1'."
    (void)qtTrId("cli.log.unknown_option");
    //% "%1 stopped."
    (void)qtTrId("cli.switch.stopped");
    //% "%1 started."
    (void)qtTrId("cli.switch.started");
    //% "Missing editor command."
    (void)qtTrId("cli.error.editor_missing");
    //% "Unexpected argument after editor help."
    (void)qtTrId("cli.error.editor_help_argument");
    //% "Unknown editor command: '%1'."
    (void)qtTrId("cli.error.editor_unknown");
    //% "Unexpected argument for 'editor %1': '%2'."
    (void)qtTrId("cli.error.editor_argument");
    //% "Editor is running."
    (void)qtTrId("cli.editor.running");
    //% "Editor stopped."
    (void)qtTrId("cli.editor.stopped");
    //% "Editor restarted."
    (void)qtTrId("cli.editor.restarted");
    //% "Missing overlay command."
    (void)qtTrId("cli.error.overlay_missing");
    //% "Unexpected argument after overlay help."
    (void)qtTrId("cli.error.overlay_help_argument");
    //% "Unknown overlay command: '%1'."
    (void)qtTrId("cli.error.overlay_unknown");
    //% "Command 'overlay %1' does not accept options."
    (void)qtTrId("cli.error.overlay_options_not_allowed");
    //% "--backend requires exactly one value: auto, wayland, x11 or win32."
    (void)qtTrId("cli.error.backend_requires_value");
    //% "--backend may only be specified once."
    (void)qtTrId("cli.error.backend_duplicate");
    //% "Unknown overlay option: '%1'."
    (void)qtTrId("cli.error.overlay_option_unknown");
    //% "Invalid backend '%1'. Choose auto, wayland, x11 or win32."
    (void)qtTrId("cli.error.backend_invalid");
    //% "The %1 backend was not built into this package."
    (void)qtTrId("cli.error.backend_not_built");
    //% "Overlay is running."
    (void)qtTrId("cli.overlay.running");
    //% "Overlay stopped."
    (void)qtTrId("cli.overlay.stopped");
    //% "Overlay restarted."
    (void)qtTrId("cli.overlay.restarted");
    //% "Overlay is not running."
    (void)qtTrId("cli.overlay.not_running");
    //% "Cannot contact the overlay."
    (void)qtTrId("cli.error.cannot_contact_overlay");
    //% "Overlay started and shown."
    (void)qtTrId("cli.overlay.started_shown");
    //% "Unexpected argument after global help."
    (void)qtTrId("cli.error.unexpected_global_help");
    //% "Unknown help topic. Choose 'editor' or 'overlay'."
    (void)qtTrId("cli.error.unknown_help_topic");
    //% "Unexpected argument after version."
    (void)qtTrId("cli.error.unexpected_version_argument");
    //% "The status command does not accept arguments."
    (void)qtTrId("cli.error.status_arguments");
    //% "Unknown command: '%1'."
    (void)qtTrId("cli.error.unknown_command");
    //% "Editor"
    (void)qtTrId("cli.component.editor");
    //% "Overlay"
    (void)qtTrId("cli.component.overlay");
    //% "Usage: cppcrosshair-overlay [--backend auto|wayland|x11]"
    (void)qtTrId("overlay.usage");
    //% "The %1 backend was not built into this package."
    (void)qtTrId("overlay.backend_not_built");
    //% "Invalid backend '%1'. Choose auto, wayland or x11."
    (void)qtTrId("overlay.backend.invalid");
    //% "Wayland backend was requested, but WAYLAND_DISPLAY is not set."
    (void)qtTrId("overlay.wayland_display_unset");
    //% "Wayland backend was requested, but the compositor does not provide a usable wlr-layer-shell connection."
    (void)qtTrId("overlay.wayland_layer_shell_unavailable");
    //% "X11 backend was requested, but DISPLAY is not set."
    (void)qtTrId("overlay.x11_display_unset");
    //% "Native Wayland layer-shell is unavailable; falling back to X11/XWayland."
    (void)qtTrId("overlay.fallback_x11");
    //% "No usable Wayland layer-shell backend is available."
    (void)qtTrId("overlay.no_layer_shell");
    //% "The available display connection has no matching compiled overlay backend."
    (void)qtTrId("overlay.no_matching_display");
    //% "No Wayland or X11 display is available."
    (void)qtTrId("overlay.no_display");
    //% "Cannot open the X11 display."
    (void)qtTrId("x11.open_display");
    //% "The X11 server does not support the Shape input-region extension."
    (void)qtTrId("x11.shape_extension");
    //% "Cannot load XPM file: %1"
    (void)qtTrId("x11.load_xpm");
    //% "The crosshair image has invalid dimensions."
    (void)qtTrId("x11.invalid_dimensions");
    //% "Cannot find a compatible X11 visual."
    (void)qtTrId("x11.no_visual");
    //% "Cannot create an X11 colormap."
    (void)qtTrId("x11.create_colormap");
    //% "Cannot create the X11 overlay window."
    (void)qtTrId("x11.create_window");
    //% "Cannot read the crosshair image pixels."
    (void)qtTrId("x11.read_pixels");
    //% "Cannot create the transparent X11 image."
    (void)qtTrId("x11.create_argb_image");
    //% "Cannot allocate the transparent X11 image buffer."
    (void)qtTrId("x11.allocate_argb_buffer");
    //% "Cannot create the transparent X11 pixmap."
    (void)qtTrId("x11.create_argb_pixmap");
    //% "Cannot create the X11 graphics context."
    (void)qtTrId("x11.create_gc");
    //% "Cannot create the overlay control socket."
    (void)qtTrId("x11.create_socket");
    //% "Wayland output has an unsupported size."
    (void)qtTrId("wayland.unsupported_output");
    //% "Cannot allocate Wayland shared-memory buffer: %1"
    (void)qtTrId("wayland.allocate_buffer");
    //% "Cannot map Wayland shared-memory buffer."
    (void)qtTrId("wayland.map_buffer");
    //% "Cannot create Wayland shared-memory pool."
    (void)qtTrId("wayland.create_pool");
    //% "Cannot create Wayland buffer."
    (void)qtTrId("wayland.create_buffer");
    //% "Failed to render a Wayland output surface."
    (void)qtTrId("wayland.render_surface");
    //% "Cannot connect to the Wayland display."
    (void)qtTrId("wayland.connect_display");
    //% "Cannot read the Wayland registry."
    (void)qtTrId("wayland.read_registry");
    //% "The Wayland compositor is missing required protocols."
    (void)qtTrId("wayland.required_protocols");
    //% "Cannot read Wayland output information."
    (void)qtTrId("wayland.read_output");
    //% "Qt could not load the crosshair image: %1"
    (void)qtTrId("wayland.load_image");
    //% "The compositor does not support buffer scaling; using 1:1 output coordinates."
    (void)qtTrId("wayland.buffer_scaling");
    //% "Cannot create a Wayland surface."
    (void)qtTrId("wayland.create_surface");
    //% "No usable Wayland outputs or layer surfaces were created."
    (void)qtTrId("wayland.no_outputs");
    //% "The compositor did not configure a layer surface."
    (void)qtTrId("wayland.configure_surface");
    //% "Cannot create the overlay control socket."
    (void)qtTrId("wayland.create_socket");
    //% "ERR failed to update Wayland surfaces"
    (void)qtTrId("wayland.update_surfaces");
    //% "ERR unknown command"
    (void)qtTrId("ipc.unknown_command");
    //% "Main menu"
    (void)qtTrId("tui.main_menu");
    //% "Show"
    (void)qtTrId("tui.show");
    //% "Hide"
    (void)qtTrId("tui.hide");
    //% "Start"
    (void)qtTrId("tui.start");
    //% "Stop"
    (void)qtTrId("tui.stop");
    //% "Overlay"
    (void)qtTrId("tui.overlay");
    //% "Show / Hide"
    (void)qtTrId("tui.show_hide");
    //% "Start / Stop"
    (void)qtTrId("tui.start_stop");
    //% "Backend"
    (void)qtTrId("tui.backend");
    //% "Status"
    (void)qtTrId("tui.status");
    //% "Editor"
    (void)qtTrId("tui.editor");
    //% "Logs"
    (void)qtTrId("tui.logs");
    //% "Overlay log"
    (void)qtTrId("tui.overlay_log");
    //% "Editor log"
    (void)qtTrId("tui.editor_log");
    //% "Quit"
    (void)qtTrId("tui.exit");
    //% "running"
    (void)qtTrId("tui.running");
    //% "stopped"
    (void)qtTrId("tui.stopped");
    //% "Up/Down: navigate   Enter: select   Q: quit"
    (void)qtTrId("tui.help");
    //% "Up/Down: select   Enter: apply   Esc: back"
    (void)qtTrId("tui.submenu_help");
    //% "Auto"
    (void)qtTrId("tui.backend_auto");
    //% "Wayland"
    (void)qtTrId("tui.backend_wayland");
    //% "X11"
    (void)qtTrId("tui.backend_x11");
    //% "Win32"
    (void)qtTrId("tui.backend_win32");
    //% "Following new entries automatically. Esc: back"
    (void)qtTrId("tui.log_help");
}
