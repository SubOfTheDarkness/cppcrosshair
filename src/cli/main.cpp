#include "ipc.hpp"

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <poll.h>
#include <string>
#include <sys/inotify.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <limits.h>
#include <unistd.h>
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
    return backend == "auto";
}

void printCompiledBackends(std::ostream& output) {
    output << "Compiled overlay backends:";
#if CPP_CROSSHAIR_HAS_X11
    output << " X11";
#endif
#if CPP_CROSSHAIR_HAS_WAYLAND
    output << " Wayland";
#endif
    output << "\n";
}

void printRootHelp() {
    std::cout
        << "CppCrosshair " << CPP_CROSSHAIR_VERSION << "\n\n"
        << "Usage: cppcrosshair <command> [arguments]\n\n"
        << "Commands:\n"
        << "  status                 Show editor and overlay status\n"
        << "  version                Show application version\n"
        << "  editor <command>       Manage the editor\n"
        << "  overlay <command>      Manage the overlay\n"
        << "  help [editor|overlay]  Show command help\n\n"
        << "Run 'cppcrosshair editor --help' or "
           "'cppcrosshair overlay --help' for component commands.\n";
    printCompiledBackends(std::cout);
}

void printEditorHelp() {
    std::cout
        << "Usage: cppcrosshair editor <command>\n\n"
        << "Commands:\n"
        << "  start       Start the editor or raise its existing window\n"
        << "  stop        Stop the editor\n"
        << "  restart     Restart the editor\n"
        << "  status      Show editor status\n"
        << "  switch      Toggle editor start/stop\n"
        << "  log         Print the editor log\n"
        << "  log -f      Follow new log entries\n\n"
        << "Options:\n"
        << "  -h, --help  Show this help\n\n"
        << "Log help: 'cppcrosshair editor log --help'.\n";
}

void printOverlayHelp() {
    std::cout
        << "Usage: cppcrosshair overlay <command> [options]\n\n"
        << "Commands:\n"
        << "  start       Start the overlay\n"
        << "  stop        Stop the overlay\n"
        << "  restart     Restart the overlay\n"
        << "  status      Show overlay status and active backend\n"
        << "  show        Show the overlay, starting it if needed\n"
        << "  hide        Hide the overlay\n"
        << "  toggle      Toggle overlay visibility\n"
        << "  switch      Toggle overlay start/stop\n"
        << "  log         Print the overlay log\n"
        << "  log -f      Follow new log entries\n\n"
        << "Options for start, restart, show and toggle:\n"
        << "  --backend auto|wayland|x11  Select rendering backend\n"
        << "  -h, --help                  Show this help\n\n"
        << "The default backend is auto: native Wayland first, then X11/XWayland.\n"
        << "An explicitly selected backend does not silently fall back.\n"
        << "Log help: 'cppcrosshair overlay log --help'.\n";
}

void printLogHelp(Service service) {
    const char* component = cppcrosshair::ipc::serviceName(service);
    std::cout
        << "Usage: cppcrosshair " << component << " log [--follow|-f]\n\n"
        << "Without options, print the complete current log.\n"
        << "With --follow or -f, print the last 10 lines and wait for new entries.\n"
        << "Stop following with Ctrl+C.\n";
}

std::filesystem::path currentExecutable() {
    char buffer[PATH_MAX] = {};
    const ssize_t length = readlink("/proc/self/exe", buffer, sizeof(buffer) - 1);
    if (length <= 0) {
        return {};
    }
    buffer[length] = '\0';
    return std::filesystem::path(buffer);
}

std::filesystem::path componentExecutable(Service service) {
    const std::string name = service == Service::Overlay
        ? "cppcrosshair-overlay"
        : "cppcrosshair-editor";

    const std::filesystem::path executable = currentExecutable();
    if (!executable.empty()) {
        const auto besideManager = executable.parent_path() / name;
        if (access(besideManager.c_str(), X_OK) == 0) {
            return besideManager;
        }

        const auto prefix = executable.parent_path().parent_path();
        const auto installedComponent =
            prefix / CPP_CROSSHAIR_LIBEXECDIR_REL / name;
        if (access(installedComponent.c_str(), X_OK) == 0) {
            return installedComponent;
        }
    }

    return {};
}

std::filesystem::path logFile(Service service) {
    const char* stateHome = std::getenv("XDG_STATE_HOME");
    std::filesystem::path base;

    if (stateHome && *stateHome) {
        base = stateHome;
    } else {
        const char* home = std::getenv("HOME");
        base = home && *home ? std::filesystem::path(home) / ".local/state"
                             : std::filesystem::path("/tmp");
    }

    base /= "cppcrosshair";
    std::error_code error;
    std::filesystem::create_directories(base, error);
    if (!error) {
        chmod(base.c_str(), 0700);
    }

    return base / (std::string(cppcrosshair::ipc::serviceName(service)) + ".log");
}

pid_t spawnComponent(Service service, const std::string& backend = "auto") {
    const auto executable = componentExecutable(service);
    if (executable.empty()) {
        std::cerr << "Cannot locate the internal "
                  << cppcrosshair::ipc::serviceName(service)
                  << " executable.\n";
        return -1;
    }

    const pid_t child = fork();
    if (child < 0) {
        std::cerr << "Cannot start component: " << std::strerror(errno) << "\n";
        return -1;
    }

    if (child == 0) {
        setsid();

        const int nullFd = open("/dev/null", O_RDONLY);
        if (nullFd >= 0) {
            dup2(nullFd, STDIN_FILENO);
            close(nullFd);
        }

        const auto log = logFile(service);
        // Keep one log file per component: a new process starts with an empty file.
        if (unlink(log.c_str()) != 0 && errno != ENOENT) {
            dprintf(STDERR_FILENO, "Cannot remove old log %s: %s\n",
                    log.c_str(), std::strerror(errno));
        }

        const int logFd = open(
            log.c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_APPEND | O_CLOEXEC, 0600);
        if (logFd >= 0) {
            dup2(logFd, STDOUT_FILENO);
            dup2(logFd, STDERR_FILENO);
            close(logFd);
        } else {
            dprintf(STDERR_FILENO, "Cannot open log %s: %s\n",
                    log.c_str(), std::strerror(errno));
            const int outputFd = open("/dev/null", O_WRONLY);
            if (outputFd >= 0) {
                dup2(outputFd, STDOUT_FILENO);
                dup2(outputFd, STDERR_FILENO);
                close(outputFd);
            }
        }

        const std::string path = executable.string();
        const std::string argumentZero = executable.filename().string();
        if (service == Service::Overlay) {
            execl(path.c_str(), argumentZero.c_str(),
                  "--backend", backend.c_str(), static_cast<char*>(nullptr));
        } else {
            execl(path.c_str(), argumentZero.c_str(), static_cast<char*>(nullptr));
        }
        _exit(127);
    }

    return child;
}

bool queryStatus(Service service, std::string& response, int timeoutMs = 1200) {
    return cppcrosshair::ipc::request(service, "STATUS", response, timeoutMs) &&
           response.rfind("OK", 0) == 0;
}

bool waitForService(Service service, pid_t child, std::string& response) {
    for (int attempt = 0; attempt < 60; ++attempt) {
        if (queryStatus(service, response)) {
            return true;
        }

        if (child > 0) {
            int status = 0;
            if (waitpid(child, &status, WNOHANG) == child) {
                child = -1;
            }
        }

        usleep(50000);
    }
    return false;
}

bool ensureRunning(Service service, bool activateEditor = false,
                   const std::string& overlayBackend = "auto") {
    std::string response;
    if (queryStatus(service, response)) {
        if (service == Service::Overlay && overlayBackend != "auto" &&
            response.find("backend=" + overlayBackend) == std::string::npos) {
            std::cerr << "Overlay is already running with a different backend. "
                         "Use 'cppcrosshair overlay restart --backend "
                      << overlayBackend << "' to switch it.\n";
            return false;
        }
        if (activateEditor) {
            cppcrosshair::ipc::request(service, "ACTIVATE", response);
        }
        return true;
    }

    const pid_t child = spawnComponent(service, overlayBackend);
    if (child < 0) {
        return false;
    }

    if (!waitForService(service, child, response)) {
        std::cerr << "The " << cppcrosshair::ipc::serviceName(service)
                  << " did not become ready. See "
                  << logFile(service) << " for details.\n";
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
        std::cerr << "The " << cppcrosshair::ipc::serviceName(service)
                  << " rejected the stop request: " << response << "\n";
        return false;
    }

    for (int attempt = 0; attempt < 40; ++attempt) {
        if (!queryStatus(service, response, 150)) {
            return true;
        }
        usleep(25000);
    }

    std::cerr << "The " << cppcrosshair::ipc::serviceName(service)
              << " did not stop within the timeout.\n";
    return false;
}

int showStatus(Service service, const char* label) {
    std::string response;
    if (queryStatus(service, response)) {
        std::cout << label << ": " << response.substr(3) << "\n";
        return 0;
    }

    std::cout << label << ": stopped\n";
    return 3;
}

int printLog(Service service) {
    const auto path = logFile(service);
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        std::cerr << "No " << cppcrosshair::ipc::serviceName(service)
                  << " log file exists at " << path << ".\n";
        return 1;
    }

    std::cout << input.rdbuf();
    if (input.bad()) {
        std::cerr << "Failed while reading log file: " << path << "\n";
        return 1;
    }
    return 0;
}

off_t printLastLogLines(int fd, std::size_t lineLimit) {
    struct stat info {};
    if (fstat(fd, &info) != 0) {
        return 0;
    }

    std::deque<std::string> lines;
    std::string currentLine;
    char buffer[4096];
    off_t position = 0;

    while (position < info.st_size) {
        const std::size_t wanted = static_cast<std::size_t>(
            std::min<off_t>(static_cast<off_t>(sizeof(buffer)), info.st_size - position));
        const ssize_t count = pread(fd, buffer, wanted, position);
        if (count < 0) {
            if (errno == EINTR) {
                continue;
            }
            break;
        }
        if (count == 0) {
            break;
        }

        for (ssize_t index = 0; index < count; ++index) {
            if (buffer[index] == '\n') {
                lines.push_back(currentLine);
                currentLine.clear();
                if (lines.size() > lineLimit) {
                    lines.pop_front();
                }
            } else {
                currentLine.push_back(buffer[index]);
            }
        }
        position += count;
    }

    if (!currentLine.empty()) {
        lines.push_back(currentLine);
        if (lines.size() > lineLimit) {
            lines.pop_front();
        }
    }

    for (const auto& line : lines) {
        std::cout << line << '\n';
    }
    std::cout.flush();
    return info.st_size;
}

bool printAppendedLogData(int fd, off_t& offset) {
    struct stat info {};
    if (fstat(fd, &info) != 0) {
        return false;
    }

    // Also handle a same-inode truncation, although normal starts replace the file.
    if (info.st_size < offset) {
        offset = 0;
    }

    char buffer[8192];
    while (offset < info.st_size) {
        const std::size_t wanted = static_cast<std::size_t>(
            std::min<off_t>(static_cast<off_t>(sizeof(buffer)), info.st_size - offset));
        const ssize_t count = pread(fd, buffer, wanted, offset);
        if (count < 0) {
            if (errno == EINTR) {
                continue;
            }
            return false;
        }
        if (count == 0) {
            break;
        }

        std::cout.write(buffer, count);
        std::cout.flush();
        offset += count;
    }
    return true;
}

int followLog(Service service) {
    const auto path = logFile(service);
    const auto directory = path.parent_path();

    const int notifyFd = inotify_init1(IN_CLOEXEC | IN_NONBLOCK);
    if (notifyFd < 0) {
        std::cerr << "Cannot follow log: inotify_init1 failed: "
                  << std::strerror(errno) << "\n";
        return 1;
    }

    const int directoryWatch = inotify_add_watch(
        notifyFd, directory.c_str(), IN_CREATE | IN_DELETE | IN_MOVED_FROM | IN_MOVED_TO);
    if (directoryWatch < 0) {
        std::cerr << "Cannot watch log directory " << directory << ": "
                  << std::strerror(errno) << "\n";
        close(notifyFd);
        return 1;
    }

    int logFd = -1;
    int fileWatch = -1;
    off_t offset = 0;
    bool hasAttachedBefore = false;

    const auto detachLog = [&]() {
        if (fileWatch >= 0) {
            inotify_rm_watch(notifyFd, fileWatch);
            fileWatch = -1;
        }
        if (logFd >= 0) {
            close(logFd);
            logFd = -1;
        }
        offset = 0;
    };

    const auto attachCurrentLog = [&]() {
        struct stat pathInfo {};
        if (stat(path.c_str(), &pathInfo) != 0) {
            if (errno != ENOENT) {
                std::cerr << "Cannot inspect log file " << path << ": "
                          << std::strerror(errno) << "\n";
            }
            detachLog();
            return;
        }

        if (logFd >= 0) {
            struct stat openInfo {};
            if (fstat(logFd, &openInfo) == 0 &&
                openInfo.st_dev == pathInfo.st_dev &&
                openInfo.st_ino == pathInfo.st_ino) {
                return;
            }
            detachLog();
        }

        logFd = open(path.c_str(), O_RDONLY | O_CLOEXEC);
        if (logFd < 0) {
            if (errno != ENOENT) {
                std::cerr << "Cannot open log file " << path << ": "
                          << std::strerror(errno) << "\n";
            }
            return;
        }

        fileWatch = inotify_add_watch(
            notifyFd, path.c_str(),
            IN_MODIFY | IN_ATTRIB | IN_CLOSE_WRITE | IN_DELETE_SELF | IN_MOVE_SELF);

        if (!hasAttachedBefore) {
            offset = printLastLogLines(logFd, 10);
            hasAttachedBefore = true;
        } else {
            offset = 0;
            if (!printAppendedLogData(logFd, offset)) {
                std::cerr << "Failed while reading log file " << path << ".\n";
            }
        }
    };

    attachCurrentLog();
    if (logFd < 0) {
        std::cout << "Waiting for log file " << path << " (Ctrl+C to stop).\n";
        std::cout.flush();
    }

    alignas(inotify_event) char events[4096];
    while (true) {
        pollfd descriptor {};
        descriptor.fd = notifyFd;
        descriptor.events = POLLIN;

        const int ready = poll(&descriptor, 1, -1);
        if (ready < 0) {
            if (errno == EINTR) {
                continue;
            }
            std::cerr << "Error while waiting for log updates: "
                      << std::strerror(errno) << "\n";
            detachLog();
            close(notifyFd);
            return 1;
        }

        if (descriptor.revents & POLLIN) {
            while (true) {
                const ssize_t count = read(notifyFd, events, sizeof(events));
                if (count < 0) {
                    if (errno == EINTR) {
                        continue;
                    }
                    if (errno == EAGAIN) {
                        break;
                    }
                    std::cerr << "Error while reading log notifications: "
                              << std::strerror(errno) << "\n";
                    detachLog();
                    close(notifyFd);
                    return 1;
                }
                if (count == 0) {
                    break;
                }
            }
        }

        attachCurrentLog();
        if (logFd >= 0 && !printAppendedLogData(logFd, offset)) {
            std::cerr << "Failed while reading log file " << path << ".\n";
            detachLog();
        }
    }
}

int handleLog(Service service, int argc, char* argv[], int firstArgument) {
    bool follow = false;
    for (int index = firstArgument; index < argc; ++index) {
        const std::string argument = argv[index];
        if (isHelpToken(argument)) {
            if (argc != firstArgument + 1) {
                std::cerr << "Unexpected argument next to log help.\n"
                          << "Run 'cppcrosshair "
                          << cppcrosshair::ipc::serviceName(service)
                          << " log --help' for log usage.\n";
                return 2;
            }
            printLogHelp(service);
            return 0;
        }

        if (argument == "--follow" || argument == "-f") {
            if (follow) {
                std::cerr << "Log follow mode was specified more than once.\n"
                          << "Run 'cppcrosshair "
                          << cppcrosshair::ipc::serviceName(service)
                          << " log --help' for log usage.\n";
                return 2;
            }
            follow = true;
            continue;
        }

        std::cerr << "Unknown log option: '" << argument << "'.\n"
                  << "Run 'cppcrosshair "
                  << cppcrosshair::ipc::serviceName(service)
                  << " log --help' for log usage.\n";
        return 2;
    }

    return follow ? followLog(service) : printLog(service);
}

int switchService(Service service) {
    std::string response;
    const char* component = cppcrosshair::ipc::serviceName(service);

    if (queryStatus(service, response)) {
        if (!stopService(service)) {
            return 1;
        }
        std::cout << component << " stopped.\n";
        return 0;
    }

    const bool activateEditor = service == Service::Editor;
    if (!ensureRunning(service, activateEditor)) {
        return 1;
    }

    std::cout << component << " started.\n";
    return 0;
}

int handleEditor(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << "Missing editor command.\n"
                  << "Run 'cppcrosshair editor --help' to see available commands.\n";
        return 2;
    }

    const std::string action = argv[2];
    if (isHelpToken(action)) {
        if (argc != 3) {
            std::cerr << "Unexpected argument after editor help.\n"
                      << "Run 'cppcrosshair editor --help' for usage.\n";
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
        std::cerr << "Unknown editor command: '" << action << "'.\n"
                  << "Run 'cppcrosshair editor --help' to see available commands.\n";
        return 2;
    }

    if (argc > 3) {
        std::cerr << "Unexpected argument for 'editor " << action
                  << "': '" << argv[3] << "'.\n"
                  << "Run 'cppcrosshair editor --help' to see available commands.\n";
        return 2;
    }

    if (action == "start") {
        if (!ensureRunning(Service::Editor, true)) {
            return 1;
        }
        std::cout << "Editor is running.\n";
        return 0;
    }

    if (action == "stop") {
        if (!stopService(Service::Editor)) return 1;
        std::cout << "Editor stopped.\n";
        return 0;
    }

    if (action == "restart") {
        if (!stopService(Service::Editor)) return 1;
        if (!ensureRunning(Service::Editor, true)) {
            return 1;
        }
        std::cout << "Editor restarted.\n";
        return 0;
    }

    if (action == "switch") {
        return switchService(Service::Editor);
    }

    return showStatus(Service::Editor, "Editor");
}

int handleOverlay(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << "Missing overlay command.\n"
                  << "Run 'cppcrosshair overlay --help' to see available commands.\n";
        return 2;
    }

    const std::string action = argv[2];
    if (isHelpToken(action)) {
        if (argc != 3) {
            std::cerr << "Unexpected argument after overlay help.\n"
                      << "Run 'cppcrosshair overlay --help' for usage.\n";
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
        std::cerr << "Unknown overlay command: '" << action << "'.\n"
                  << "Run 'cppcrosshair overlay --help' to see available commands.\n";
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
            std::cerr << "Command 'overlay " << action
                      << "' does not accept options.\n"
                      << "Run 'cppcrosshair overlay --help' to see available commands.\n";
            return 2;
        }

        std::string value;
        if (argument == "--backend") {
            if (backendOptionSpecified || index + 1 >= argc) {
                std::cerr << "--backend requires exactly one value: auto, wayland or x11.\n"
                          << "Run 'cppcrosshair overlay --help' for usage.\n";
                return 2;
            }
            backendOptionSpecified = true;
            value = argv[++index];
        } else if (argument.rfind("--backend=", 0) == 0) {
            if (backendOptionSpecified) {
                std::cerr << "--backend may only be specified once.\n"
                          << "Run 'cppcrosshair overlay --help' for usage.\n";
                return 2;
            }
            backendOptionSpecified = true;
            value = argument.substr(10);
        } else {
            std::cerr << "Unknown overlay option: '" << argument << "'.\n"
                      << "Run 'cppcrosshair overlay --help' to see available commands.\n";
            return 2;
        }

        if (value != "auto" && value != "wayland" && value != "x11") {
            std::cerr << "Invalid backend '" << value
                      << "'. Choose auto, wayland or x11.\n"
                      << "Run 'cppcrosshair overlay --help' for usage.\n";
            return 2;
        }
        backend = value;
    }

    if (backendOptionSpecified && backend != "auto" && !backendBuilt(backend)) {
        std::cerr << "The " << backend << " backend was not built into this package.\n"
                  << "Rebuild with -DCPPCROSSHAIR_ENABLE_"
                  << (backend == "wayland" ? "WAYLAND" : "X11")
                  << "=ON.\n";
        return 1;
    }

    if (action == "start") {
        if (!ensureRunning(Service::Overlay, false, backend)) {
            return 1;
        }
        std::cout << "Overlay is running.\n";
        return 0;
    }

    if (action == "stop") {
        if (!stopService(Service::Overlay)) return 1;
        std::cout << "Overlay stopped.\n";
        return 0;
    }

    if (action == "restart") {
        if (!stopService(Service::Overlay)) return 1;
        if (!ensureRunning(Service::Overlay, false, backend)) {
            return 1;
        }
        std::cout << "Overlay restarted.\n";
        return 0;
    }

    if (action == "status") {
        return showStatus(Service::Overlay, "Overlay");
    }

    if (action == "switch") {
        return switchService(Service::Overlay);
    }

    if (action == "hide") {
        std::string response;
        if (!queryStatus(Service::Overlay, response)) {
            std::cout << "Overlay is not running.\n";
            return 0;
        }
        if (!cppcrosshair::ipc::request(Service::Overlay, "HIDE", response)) {
            std::cerr << "Cannot contact the overlay.\n";
            return 1;
        }
        std::cout << response << "\n";
        return response.rfind("OK", 0) == 0 ? 0 : 1;
    }

    if (action == "show") {
        if (!ensureRunning(Service::Overlay, false, backend)) {
            return 1;
        }
        std::string response;
        if (!cppcrosshair::ipc::request(Service::Overlay, "SHOW", response)) {
            std::cerr << "Cannot contact the overlay.\n";
            return 1;
        }
        std::cout << response << "\n";
        return response.rfind("OK", 0) == 0 ? 0 : 1;
    }

    if (action == "toggle") {
        std::string response;
        if (!queryStatus(Service::Overlay, response)) {
            if (!ensureRunning(Service::Overlay, false, backend)) {
                return 1;
            }
            std::cout << "Overlay started and shown.\n";
            return 0;
        }
        if (backendOptionSpecified && backend != "auto" &&
            response.find("backend=" + backend) == std::string::npos) {
            std::cerr << "Overlay is already running with a different backend. "
                         "Use 'cppcrosshair overlay restart --backend "
                      << backend << "' to switch it.\n";
            return 1;
        }
        if (!cppcrosshair::ipc::request(Service::Overlay, "TOGGLE", response)) {
            std::cerr << "Cannot contact the overlay.\n";
            return 1;
        }
        std::cout << response << "\n";
        return response.rfind("OK", 0) == 0 ? 0 : 1;
    }

    return 2;
}

int printUsageError(const std::string& error, const std::string& helpCommand) {
    std::cerr << error << "\nRun '" << helpCommand << "' for usage.\n";
    return 2;
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc == 1) {
        printRootHelp();
        return 0;
    }

    const std::string command = argv[1];
    if (command == "--help" || command == "-h") {
        if (argc != 2) {
            return printUsageError("Unexpected argument after global help.",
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
            "Unknown help topic. Choose 'editor' or 'overlay'.",
            "cppcrosshair --help");
    }

    if (command == "version" || command == "--version" || command == "-v") {
        if (argc != 2) {
            return printUsageError("Unexpected argument after version.",
                                   "cppcrosshair --help");
        }
        std::cout << "CppCrosshair " << CPP_CROSSHAIR_VERSION << "\n";
        return 0;
    }

    if (command == "status") {
        if (argc != 2) {
            return printUsageError("The status command does not accept arguments.",
                                   "cppcrosshair --help");
        }
        const int overlay = showStatus(Service::Overlay, "Overlay");
        const int editor = showStatus(Service::Editor, "Editor");
        return overlay == 0 || editor == 0 ? 0 : 3;
    }

    if (command == "editor") {
        return handleEditor(argc, argv);
    }
    if (command == "overlay") {
        return handleOverlay(argc, argv);
    }

    std::cerr << "Unknown command: '" << command << "'.\n"
              << "Run 'cppcrosshair --help' to see available commands.\n";
    return 2;
}
