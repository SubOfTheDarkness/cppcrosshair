#include "ipc.hpp"
#include "config.hpp"
#include "i18n.hpp"
#include "process-manager.hpp"

#include <QCoreApplication>
#include <QFile>
#include <QFileDevice>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QEventLoop>
#include <QThread>
#include <QTimer>

#include <algorithm>
#include <deque>
#include <iostream>
#include <string>
#include <vector>

#ifndef CPP_CROSSHAIR_VERSION
#define CPP_CROSSHAIR_VERSION "2.0.0"
#endif

#ifndef CPP_CROSSHAIR_LIBEXECDIR_REL
#define CPP_CROSSHAIR_LIBEXECDIR_REL "libexec/cppcrosshair"
#endif

#ifndef CPP_CROSSHAIR_HAS_X11
#define CPP_CROSSHAIR_HAS_X11 0
#endif

#ifndef CPP_CROSSHAIR_HAS_WAYLAND
#define CPP_CROSSHAIR_HAS_WAYLAND 0
#endif

#ifndef CPP_CROSSHAIR_HAS_WINDOWS
#define CPP_CROSSHAIR_HAS_WINDOWS 0
#endif

namespace {

using cppcrosshair::ipc::Service;

bool isHelpToken(const std::string& value) {
    return value == "help" || value == "--help" || value == "-h";
}

bool backendBuilt(const std::string& backend) {
    if (backend == "x11") {
        return CPP_CROSSHAIR_HAS_X11 != 0;
    }
    if (backend == "wayland") {
        return CPP_CROSSHAIR_HAS_WAYLAND != 0;
    }
    if (backend == "win32") {
        return CPP_CROSSHAIR_HAS_WINDOWS != 0;
    }
    return backend == "auto";
}

void printCompiledBackends(std::ostream& output) {
    output << cppcrosshair::i18n::text("cli.help.compiled_backends");
#if CPP_CROSSHAIR_HAS_X11
    output << " X11";
#endif
#if CPP_CROSSHAIR_HAS_WAYLAND
    output << " Wayland";
#endif
#if CPP_CROSSHAIR_HAS_WINDOWS
    output << " Win32";
#endif
    output << "\n";
}

void printRootHelp() {
    std::cout << cppcrosshair::i18n::format(
        "cli.help.root", std::string(CPP_CROSSHAIR_VERSION)) << "\n";
    printCompiledBackends(std::cout);
}

void printEditorHelp() {
    std::cout << cppcrosshair::i18n::text("cli.help.editor") << "\n";
}

void printOverlayHelp() {
    std::string help = cppcrosshair::i18n::text("cli.help.overlay");
#if CPP_CROSSHAIR_HAS_WINDOWS
    const std::string linuxBackends = "auto|wayland|x11";
    const std::string windowsBackends = "auto|win32";
    const auto backendList = help.find(linuxBackends);
    if (backendList != std::string::npos) {
        help.replace(backendList, linuxBackends.size(), windowsBackends);
    }
#endif
    std::cout << help << "\n";
}

void printLogHelp(Service service) {
    const char* component = cppcrosshair::ipc::serviceName(service);
    std::cout << cppcrosshair::i18n::format(
        "cli.help.log", std::string(component)) << "\n";
}

void printOverlayVisibilityResponse(const std::string& response) {
    if (response == "OK visible") {
        std::cout << cppcrosshair::i18n::text("cli.overlay.visible") << "\n";
    } else if (response == "OK hidden") {
        std::cout << cppcrosshair::i18n::text("cli.overlay.hidden") << "\n";
    } else if (response.rfind("ERR ", 0) == 0) {
        std::cerr << response << "\n";
    } else {
        std::cout << response << "\n";
    }
}

QString logFile(Service service) {
    return cppcrosshair::AppPaths::logFile(
        QString::fromLatin1(cppcrosshair::ipc::serviceName(service)));
}

std::string toUtf8(const QString& value) {
    const QByteArray bytes = value.toUtf8();
    return std::string(bytes.constData(), static_cast<std::size_t>(bytes.size()));
}

bool queryStatus(Service service, std::string& response, int timeoutMs = 1200) {
    return cppcrosshair::ipc::request(service, "STATUS", response, timeoutMs) &&
           response.rfind("OK", 0) == 0;
}

bool waitForService(Service service, std::string& response) {
    for (int attempt = 0; attempt < 60; ++attempt) {
        if (queryStatus(service, response)) {
            return true;
        }
        QThread::msleep(50);
    }
    return false;
}

bool ensureRunning(Service service, bool activateEditor = false,
                   const std::string& overlayBackend = "auto") {
    std::string response;
    if (queryStatus(service, response)) {
        if (service == Service::Overlay && overlayBackend != "auto" &&
            response.find("backend=" + overlayBackend) == std::string::npos) {
            std::cerr << cppcrosshair::i18n::format(
                "cli.error.overlay_backend_mismatch", overlayBackend) << "\n";
            return false;
        }
        if (activateEditor) {
            cppcrosshair::ipc::request(service, "ACTIVATE", response);
        }
        return true;
    }

    QString startError;
    const QString backend = service == Service::Overlay
        ? QString::fromStdString(overlayBackend)
        : QString{};
    if (!cppcrosshair::ProcessManager::startDetached(service, backend, &startError)) {
        std::cerr << cppcrosshair::i18n::format(
            "cli.error.cannot_start_component", toUtf8(startError)) << "\n";
        return false;
    }

    if (!waitForService(service, response)) {
        std::cerr << cppcrosshair::i18n::format(
            "cli.error.component_not_ready",
            std::string(cppcrosshair::ipc::serviceName(service)),
            toUtf8(logFile(service))) << "\n";
        return false;
    }

    if (activateEditor) {
        cppcrosshair::ipc::request(service, "ACTIVATE", response);
    }

    return true;
}

bool stopService(Service service) {
    std::string response;
    if (!cppcrosshair::ipc::request(service, "STOP", response)) {
        // An already stopped component is success; an unresponsive one is not.
        return !queryStatus(service, response, 150);
    }

    if (response.rfind("OK", 0) != 0) {
        std::cerr << cppcrosshair::i18n::format(
            "cli.error.stop_rejected",
            std::string(cppcrosshair::ipc::serviceName(service)), response) << "\n";
        return false;
    }

    for (int attempt = 0; attempt < 40; ++attempt) {
        if (!queryStatus(service, response, 150)) {
            return true;
        }
        QThread::msleep(25);
    }

    std::cerr << cppcrosshair::i18n::format(
        "cli.error.did_not_stop",
        std::string(cppcrosshair::ipc::serviceName(service))) << "\n";
    return false;
}

int showStatus(Service service, const std::string& label) {
    std::string response;
    if (queryStatus(service, response)) {
        const std::string active = cppcrosshair::i18n::text("cli.status.active");
        std::string suffix;
        if (response.rfind("OK running", 0) == 0) {
            suffix = response.substr(10);
        }
        std::cout << cppcrosshair::i18n::format(
            "cli.status.running", label, active) << suffix << "\n";
        return 0;
    }

    std::cout << cppcrosshair::i18n::format("cli.status.stopped", label) << "\n";
    return 3;
}

int printLog(Service service) {
    const QString path = logFile(service);
    QFile input(path);
    if (path.isEmpty() || !input.open(QIODevice::ReadOnly)) {
        std::cerr << cppcrosshair::i18n::format(
            "cli.log.missing",
            std::string(cppcrosshair::ipc::serviceName(service)), toUtf8(path)) << "\n";
        return 1;
    }

    while (!input.atEnd()) {
        const QByteArray chunk = input.read(8192);
        if (chunk.isEmpty()) {
            if (input.error() != QFileDevice::NoError) {
                std::cerr << cppcrosshair::i18n::format(
                    "cli.log.read_failed", toUtf8(path)) << "\n";
                return 1;
            }
            break;
        }
        std::cout.write(chunk.constData(), chunk.size());
    }

    return input.error() == QFileDevice::NoError ? 0 : 1;
}

qint64 printLastLogLines(QFile& file, std::size_t lineLimit) {
    if (!file.seek(0)) {
        return 0;
    }

    std::deque<QByteArray> lines;
    QByteArray currentLine;
    while (!file.atEnd()) {
        const QByteArray chunk = file.read(4096);
        if (chunk.isEmpty()) {
            if (file.error() != QFileDevice::NoError) {
                break;
            }
            break;
        }

        for (const char character : chunk) {
            if (character == '\n') {
                lines.push_back(currentLine);
                currentLine.clear();
                if (lines.size() > lineLimit) {
                    lines.pop_front();
                }
            } else {
                currentLine.append(character);
            }
        }
    }

    if (!currentLine.isEmpty()) {
        lines.push_back(currentLine);
        if (lines.size() > lineLimit) {
            lines.pop_front();
        }
    }

    for (const QByteArray& line : lines) {
        std::cout.write(line.constData(), line.size());
        std::cout << '\n';
    }
    std::cout.flush();

    const qint64 end = file.size();
    file.seek(end);
    return end;
}

bool printAppendedLogData(QFile& file, qint64& offset) {
    const qint64 size = file.size();
    if (size < 0) {
        return false;
    }

    // A component restart can truncate the existing file without replacing it.
    if (size < offset) {
        offset = 0;
    }
    if (!file.seek(offset)) {
        return false;
    }

    while (!file.atEnd()) {
        const QByteArray chunk = file.read(8192);
        if (chunk.isEmpty()) {
            if (file.error() != QFileDevice::NoError) {
                return false;
            }
            break;
        }

        std::cout.write(chunk.constData(), chunk.size());
        std::cout.flush();
        offset = file.pos();
    }

    return file.error() == QFileDevice::NoError;
}

int followLog(Service service) {
    const QString path = logFile(service);
    const QString directory = QFileInfo(path).absolutePath();
    if (path.isEmpty() || !cppcrosshair::AppPaths::ensureDirectory(directory)) {
        std::cerr << cppcrosshair::i18n::format(
            "cli.log.follow_init_failed", std::string("could not prepare log directory")) << "\n";
        return 1;
    }

    QFileSystemWatcher watcher;
    if (!watcher.addPath(directory)) {
        std::cerr << cppcrosshair::i18n::format(
            "cli.log.watch_directory_failed", toUtf8(directory),
            std::string("file system watch could not be created")) << "\n";
        return 1;
    }

    QFile file(path);
    qint64 offset = 0;
    bool attachedBefore = false;
    bool reopenRequested = false;
    bool watchingFile = false;

    const auto attachCurrentLog = [&]() -> bool {
        if (file.isOpen()) {
            file.close();
        }
        if (!QFileInfo::exists(path)) {
            offset = 0;
            watchingFile = false;
            return false;
        }

        file.setFileName(path);
        if (!file.open(QIODevice::ReadOnly)) {
            std::cerr << cppcrosshair::i18n::format(
                "cli.log.open_failed", toUtf8(path),
                toUtf8(file.errorString())) << "\n";
            return false;
        }

        watchingFile = watcher.files().contains(path) || watcher.addPath(path);
        if (!attachedBefore) {
            offset = printLastLogLines(file, 10);
            attachedBefore = true;
        } else {
            offset = 0;
            if (!printAppendedLogData(file, offset)) {
                std::cerr << cppcrosshair::i18n::format(
                    "cli.log.read_failed", toUtf8(path)) << "\n";
                return false;
            }
        }
        return true;
    };

    if (!attachCurrentLog()) {
        std::cout << cppcrosshair::i18n::format(
            "cli.log.waiting", toUtf8(path)) << "\n";
        std::cout.flush();
    }

    QObject::connect(&watcher, &QFileSystemWatcher::fileChanged,
                     &watcher, [&](const QString&) {
        // QFileSystemWatcher drops a file watch after replacement/removal.
        // Appends are detected by the short polling interval below.
        if (!watcher.files().contains(path)) {
            reopenRequested = true;
        }
    });

    QObject::connect(&watcher, &QFileSystemWatcher::directoryChanged,
                     &watcher, [&](const QString&) {
        if (!QFileInfo::exists(path)) {
            if (file.isOpen()) {
                file.close();
            }
            watchingFile = false;
            offset = 0;
        } else if (!watchingFile || !watcher.files().contains(path)) {
            reopenRequested = true;
        }
    });

    QEventLoop eventLoop;
    QTimer timer;
    timer.setInterval(100);
    QObject::connect(&timer, &QTimer::timeout, &eventLoop, [&]() {
        if (reopenRequested) {
            reopenRequested = false;
            attachCurrentLog();
        } else if (!file.isOpen() && QFileInfo::exists(path)) {
            attachCurrentLog();
        }

        if (file.isOpen()) {
            if (!printAppendedLogData(file, offset)) {
                std::cerr << cppcrosshair::i18n::format(
                    "cli.log.read_failed", toUtf8(path)) << "\n";
                file.close();
                watchingFile = false;
                offset = 0;
            }
        }
    });
    timer.start();
    return eventLoop.exec();
}

int handleLog(Service service, int argc, char* argv[], int firstArgument) {
    const std::string helpCommand =
        std::string("cppcrosshair ") +
        cppcrosshair::ipc::serviceName(service) + " log --help";
    bool follow = false;
    for (int index = firstArgument; index < argc; ++index) {
        const std::string argument = argv[index];
        if (isHelpToken(argument)) {
            if (argc != firstArgument + 1) {
                std::cerr << cppcrosshair::i18n::text("cli.log.help_unexpected") << "\n"
                          << cppcrosshair::i18n::format(
                              "cli.help.log_usage",
                              std::string("cppcrosshair ") +
                                  cppcrosshair::ipc::serviceName(service) +
                                  " log --help") << "\n";
                return 2;
            }
            printLogHelp(service);
            return 0;
        }

        if (argument == "--follow" || argument == "-f") {
            if (follow) {
                std::cerr << cppcrosshair::i18n::text("cli.log.follow_duplicate") << "\n"
                          << cppcrosshair::i18n::format(
                              "cli.help.log_usage", helpCommand) << "\n";
                return 2;
            }
            follow = true;
            continue;
        }

        std::cerr << cppcrosshair::i18n::format(
                      "cli.log.unknown_option", argument) << "\n"
                  << cppcrosshair::i18n::format(
                      "cli.help.log_usage", helpCommand) << "\n";
        return 2;
    }

    return follow ? followLog(service) : printLog(service);
}

int switchService(Service service) {
    std::string response;

    if (queryStatus(service, response)) {
        if (!stopService(service)) {
            return 1;
        }
        std::cout << cppcrosshair::i18n::format(
            "cli.switch.stopped",
            service == Service::Overlay ? cppcrosshair::i18n::text("cli.component.overlay")
                                        : cppcrosshair::i18n::text("cli.component.editor")) << "\n";
        return 0;
    }

    const bool activateEditor = service == Service::Editor;
    if (!ensureRunning(service, activateEditor)) {
        return 1;
    }

    std::cout << cppcrosshair::i18n::format(
        "cli.switch.started",
        service == Service::Overlay ? cppcrosshair::i18n::text("cli.component.overlay")
                                    : cppcrosshair::i18n::text("cli.component.editor")) << "\n";
    return 0;
}

int handleEditor(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << cppcrosshair::i18n::text("cli.error.editor_missing") << "\n"
                  << cppcrosshair::i18n::format(
                      "cli.help.commands", std::string("cppcrosshair editor --help")) << "\n";
        return 2;
    }

    const std::string action = argv[2];
    if (isHelpToken(action)) {
        if (argc != 3) {
            std::cerr << cppcrosshair::i18n::text("cli.error.editor_help_argument") << "\n"
                      << cppcrosshair::i18n::format(
                          "cli.help.usage", std::string("cppcrosshair editor --help")) << "\n";
            return 2;
        }
        printEditorHelp();
        return 0;
    }

    if (action == "log") {
        return handleLog(Service::Editor, argc, argv, 3);
    }

    if (action != "start" && action != "stop" &&
        action != "restart" && action != "status" && action != "switch") {
        std::cerr << cppcrosshair::i18n::format(
            "cli.error.editor_unknown", action) << "\n"
                  << cppcrosshair::i18n::format(
                      "cli.help.commands", std::string("cppcrosshair editor --help")) << "\n";
        return 2;
    }

    if (argc > 3) {
        std::cerr << cppcrosshair::i18n::format(
            "cli.error.editor_argument", action, std::string(argv[3])) << "\n"
                  << cppcrosshair::i18n::format(
                      "cli.help.commands", std::string("cppcrosshair editor --help")) << "\n";
        return 2;
    }

    if (action == "start") {
        if (!ensureRunning(Service::Editor, true)) {
            return 1;
        }
        std::cout << cppcrosshair::i18n::text("cli.editor.running") << "\n";
        return 0;
    }

    if (action == "stop") {
        if (!stopService(Service::Editor)) return 1;
        std::cout << cppcrosshair::i18n::text("cli.editor.stopped") << "\n";
        return 0;
    }

    if (action == "restart") {
        if (!stopService(Service::Editor)) return 1;
        if (!ensureRunning(Service::Editor, true)) {
            return 1;
        }
        std::cout << cppcrosshair::i18n::text("cli.editor.restarted") << "\n";
        return 0;
    }

    if (action == "switch") {
        return switchService(Service::Editor);
    }

    return showStatus(Service::Editor, cppcrosshair::i18n::text("cli.component.editor"));
}

int handleOverlay(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << cppcrosshair::i18n::text("cli.error.overlay_missing") << "\n"
                  << cppcrosshair::i18n::format(
                          "cli.help.commands", std::string("cppcrosshair overlay --help")) << "\n";
        return 2;
    }

    const std::string action = argv[2];
    if (isHelpToken(action)) {
        if (argc != 3) {
            std::cerr << cppcrosshair::i18n::text("cli.error.overlay_help_argument") << "\n"
                      << cppcrosshair::i18n::format(
                          "cli.help.usage", std::string("cppcrosshair overlay --help")) << "\n";
            return 2;
        }
        printOverlayHelp();
        return 0;
    }

    if (action == "log") {
        return handleLog(Service::Overlay, argc, argv, 3);
    }

    if (action != "start" && action != "stop" && action != "restart" &&
        action != "status" && action != "show" && action != "hide" &&
        action != "toggle" && action != "switch") {
        std::cerr << cppcrosshair::i18n::format(
            "cli.error.overlay_unknown", action) << "\n"
                  << cppcrosshair::i18n::format(
                          "cli.help.commands", std::string("cppcrosshair overlay --help")) << "\n";
        return 2;
    }

    const bool backendAllowed =
        action == "start" || action == "restart" ||
        action == "show" || action == "toggle";
    std::string backend = "auto";
    bool backendOptionSpecified = false;

    for (int index = 3; index < argc; ++index) {
        const std::string argument = argv[index];
        if (isHelpToken(argument)) {
            printOverlayHelp();
            return 0;
        }

        if (!backendAllowed) {
            std::cerr << cppcrosshair::i18n::format(
                "cli.error.overlay_options_not_allowed", action) << "\n"
                      << cppcrosshair::i18n::format(
                          "cli.help.commands", std::string("cppcrosshair overlay --help")) << "\n";
            return 2;
        }

        std::string value;
        if (argument == "--backend") {
            if (backendOptionSpecified || index + 1 >= argc) {
                std::cerr << cppcrosshair::i18n::text("cli.error.backend_requires_value") << "\n"
                          << cppcrosshair::i18n::format(
                          "cli.help.usage", std::string("cppcrosshair overlay --help")) << "\n";
                return 2;
            }
            backendOptionSpecified = true;
            value = argv[++index];
        } else if (argument.rfind("--backend=", 0) == 0) {
            if (backendOptionSpecified) {
                std::cerr << cppcrosshair::i18n::text("cli.error.backend_duplicate") << "\n"
                          << cppcrosshair::i18n::format(
                          "cli.help.usage", std::string("cppcrosshair overlay --help")) << "\n";
                return 2;
            }
            backendOptionSpecified = true;
            value = argument.substr(10);
        } else {
            std::cerr << cppcrosshair::i18n::format(
                "cli.error.overlay_option_unknown", argument) << "\n"
                      << cppcrosshair::i18n::format(
                          "cli.help.commands", std::string("cppcrosshair overlay --help")) << "\n";
            return 2;
        }

        if (value != "auto" && value != "wayland" &&
            value != "x11" && value != "win32") {
            std::cerr << cppcrosshair::i18n::format(
                "cli.error.backend_invalid", value) << "\n"
                      << cppcrosshair::i18n::format(
                          "cli.help.usage", std::string("cppcrosshair overlay --help")) << "\n";
            return 2;
        }
        backend = value;
    }

    if (backendOptionSpecified && backend != "auto" && !backendBuilt(backend)) {
        std::cerr << cppcrosshair::i18n::format(
            "cli.error.backend_not_built", backend,
            backend == "wayland" ? std::string("WAYLAND") :
                backend == "win32" ? std::string("WIN32") : std::string("X11")) << "\n";
        return 1;
    }

    if (action == "start") {
        if (!ensureRunning(Service::Overlay, false, backend)) {
            return 1;
        }
        std::cout << cppcrosshair::i18n::text("cli.overlay.running") << "\n";
        return 0;
    }

    if (action == "stop") {
        if (!stopService(Service::Overlay)) return 1;
        std::cout << cppcrosshair::i18n::text("cli.overlay.stopped") << "\n";
        return 0;
    }

    if (action == "restart") {
        if (!stopService(Service::Overlay)) return 1;
        if (!ensureRunning(Service::Overlay, false, backend)) {
            return 1;
        }
        std::cout << cppcrosshair::i18n::text("cli.overlay.restarted") << "\n";
        return 0;
    }

    if (action == "status") {
        return showStatus(Service::Overlay, cppcrosshair::i18n::text("cli.component.overlay"));
    }

    if (action == "switch") {
        return switchService(Service::Overlay);
    }

    if (action == "hide") {
        std::string response;
        if (!queryStatus(Service::Overlay, response)) {
            std::cout << cppcrosshair::i18n::text("cli.overlay.not_running") << "\n";
            return 0;
        }
        if (!cppcrosshair::ipc::request(Service::Overlay, "HIDE", response)) {
            std::cerr << cppcrosshair::i18n::text("cli.error.cannot_contact_overlay") << "\n";
            return 1;
        }
        printOverlayVisibilityResponse(response);
        return response.rfind("OK", 0) == 0 ? 0 : 1;
    }

    if (action == "show") {
        if (!ensureRunning(Service::Overlay, false, backend)) {
            return 1;
        }
        std::string response;
        if (!cppcrosshair::ipc::request(Service::Overlay, "SHOW", response)) {
            std::cerr << cppcrosshair::i18n::text("cli.error.cannot_contact_overlay") << "\n";
            return 1;
        }
        printOverlayVisibilityResponse(response);
        return response.rfind("OK", 0) == 0 ? 0 : 1;
    }

    if (action == "toggle") {
        std::string response;
        if (!queryStatus(Service::Overlay, response)) {
            if (!ensureRunning(Service::Overlay, false, backend)) {
                return 1;
            }
            std::cout << cppcrosshair::i18n::text("cli.overlay.started_shown") << "\n";
            return 0;
        }
        if (backendOptionSpecified && backend != "auto" &&
            response.find("backend=" + backend) == std::string::npos) {
            std::cerr << cppcrosshair::i18n::format(
                "cli.error.overlay_backend_mismatch", backend) << "\n";
            return 1;
        }
        if (!cppcrosshair::ipc::request(Service::Overlay, "TOGGLE", response)) {
            std::cerr << cppcrosshair::i18n::text("cli.error.cannot_contact_overlay") << "\n";
            return 1;
        }
        printOverlayVisibilityResponse(response);
        return response.rfind("OK", 0) == 0 ? 0 : 1;
    }

    return 2;
}

int handleLanguage(QCoreApplication& application, int argc, char* argv[]) {
    if (argc == 3 && (std::string(argv[2]) == "--help" ||
                      std::string(argv[2]) == "-h")) {
        std::cout << cppcrosshair::i18n::text("cli.language.usage") << "\n";
        return 0;
    }
    if (argc > 3) {
        std::cerr << cppcrosshair::i18n::text("cli.language.usage") << "\n";
        return 2;
    }

    auto config = cppcrosshair::loadConfig();
    if (argc == 2) {
        const std::string configured =
            config.language == "system" ? cppcrosshair::i18n::text("cli.language.system")
            : config.language == "ru" ? cppcrosshair::i18n::text("cli.language.russian")
                                      : cppcrosshair::i18n::text("cli.language.english");
        const QString effective =
            cppcrosshair::i18n::effectiveLanguage(config.language);
        const std::string effectiveName = effective == "ru"
            ? cppcrosshair::i18n::text("cli.language.russian")
            : cppcrosshair::i18n::text("cli.language.english");
        std::cout << cppcrosshair::i18n::format(
            "cli.language.current", configured, effectiveName) << "\n";
        return 0;
    }

    const std::string requested = argv[2];
    if (requested != "system" && requested != "en" && requested != "ru") {
        std::cerr << cppcrosshair::i18n::format(
            "cli.language.invalid", requested) << "\n";
        return 2;
    }

    config.language = requested;
    if (!cppcrosshair::saveConfig(config)) {
        std::cerr << cppcrosshair::i18n::text("cli.language.save_failed") << "\n";
        return 1;
    }

    cppcrosshair::i18n::installTranslations(application, config.language);
    std::string response;
    cppcrosshair::ipc::request(Service::Editor, "RELOAD_LANGUAGE", response);
    cppcrosshair::ipc::request(Service::Overlay, "RELOAD_LANGUAGE", response);

    const QString effective =
        cppcrosshair::i18n::effectiveLanguage(config.language);
    const std::string languageName = effective == "ru"
        ? cppcrosshair::i18n::text("cli.language.russian")
        : cppcrosshair::i18n::text("cli.language.english");
    std::cout << cppcrosshair::i18n::format(
        "cli.language.updated", languageName) << "\n";
    return 0;
}

int printUsageError(const std::string& error, const std::string& helpCommand) {
    std::cerr << error << "\n" << cppcrosshair::i18n::format(
        "cli.help.usage", helpCommand) << "\n";
    return 2;
}

} // namespace

int main(int argc, char* argv[]) {
    QCoreApplication application(argc, argv);
    cppcrosshair::i18n::installTranslations(
        application, cppcrosshair::loadConfig().language);
    if (argc == 1) {
        printRootHelp();
        return 0;
    }

    const std::string command = argv[1];
    if (command == "--help" || command == "-h") {
        if (argc != 2) {
            return printUsageError(
                cppcrosshair::i18n::text("cli.error.unexpected_global_help"),
                "cppcrosshair --help");
        }
        printRootHelp();
        return 0;
    }

    if (command == "help") {
        if (argc == 2) {
            printRootHelp();
            return 0;
        }
        if (argc == 3 && std::string(argv[2]) == "editor") {
            printEditorHelp();
            return 0;
        }
        if (argc == 3 && std::string(argv[2]) == "overlay") {
            printOverlayHelp();
            return 0;
        }
        return printUsageError(
            cppcrosshair::i18n::text("cli.error.unknown_help_topic"),
            "cppcrosshair --help");
    }

    if (command == "version" || command == "--version" || command == "-v") {
        if (argc != 2) {
            return printUsageError(
                cppcrosshair::i18n::text("cli.error.unexpected_version_argument"),
                "cppcrosshair --help");
        }
        std::cout << "CppCrosshair " << CPP_CROSSHAIR_VERSION << "\n";
        return 0;
    }

    if (command == "status") {
        if (argc != 2) {
            return printUsageError(
                cppcrosshair::i18n::text("cli.error.status_arguments"),
                "cppcrosshair --help");
        }
        const int overlay = showStatus(
            Service::Overlay, cppcrosshair::i18n::text("cli.component.overlay"));
        const int editor = showStatus(
            Service::Editor, cppcrosshair::i18n::text("cli.component.editor"));
        return overlay == 0 || editor == 0 ? 0 : 3;
    }

    if (command == "editor") {
        return handleEditor(argc, argv);
    }
    if (command == "overlay") {
        return handleOverlay(argc, argv);
    }
    if (command == "language") {
        return handleLanguage(application, argc, argv);
    }

    std::cerr << cppcrosshair::i18n::format(
        "cli.error.unknown_command", command) << "\n"
              << cppcrosshair::i18n::format(
                  "cli.help.commands", std::string("cppcrosshair --help")) << "\n";
    return 2;
}
