#include "ipc.hpp"

#include <cerrno>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <string>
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

bool backendBuilt(const std::string& backend) {
    if (backend == "x11") {
        return CPP_CROSSHAIR_HAS_X11 != 0;
    }
    if (backend == "wayland") {
        return CPP_CROSSHAIR_HAS_WAYLAND != 0;
    }
    return backend == "auto";
}

void printHelp() {
    std::cout
        << "CppCrosshair " << CPP_CROSSHAIR_VERSION << "\n\n"
        << "Usage:\n"
        << "  cppcrosshair status\n"
        << "  cppcrosshair version\n"
        << "  cppcrosshair help\n\n"
        << "  cppcrosshair editor start|stop|restart|status\n"
        << "  cppcrosshair overlay start|restart|show|toggle [--backend auto|wayland|x11]\n"
        << "  cppcrosshair overlay stop|hide|status\n\n"
        << "Compiled overlay backends:";
#if CPP_CROSSHAIR_HAS_X11
    std::cout << " X11";
#endif
#if CPP_CROSSHAIR_HAS_WAYLAND
    std::cout << " Wayland";
#endif
    std::cout << "\n";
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
        const int logFd = open(log.c_str(), O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0600);
        if (logFd >= 0) {
            dup2(logFd, STDOUT_FILENO);
            dup2(logFd, STDERR_FILENO);
            close(logFd);
        } else {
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

int handleEditor(const std::string& action) {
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

    if (action == "status") {
        return showStatus(Service::Editor, "Editor");
    }

    std::cerr << "Unknown editor action: " << action << "\n";
    printHelp();
    return 2;
}

int handleOverlay(const std::string& action, const std::string& backend,
                  bool backendOptionSpecified) {
    if (backendOptionSpecified && action != "start" && action != "restart" &&
        action != "show" && action != "toggle") {
        std::cerr << "--backend can only be used with overlay start, restart, show or toggle.\n";
        return 2;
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

    std::cerr << "Unknown overlay action: " << action << "\n";
    printHelp();
    return 2;
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc == 1) {
        printHelp();
        return 0;
    }

    const std::string command = argv[1];
    if (command == "help" || command == "--help" || command == "-h") {
        printHelp();
        return 0;
    }

    if (command == "version" || command == "--version" || command == "-v") {
        std::cout << "CppCrosshair " << CPP_CROSSHAIR_VERSION << "\n";
        return 0;
    }

    if (command == "status") {
        const int overlay = showStatus(Service::Overlay, "Overlay");
        const int editor = showStatus(Service::Editor, "Editor");
        return overlay == 0 || editor == 0 ? 0 : 3;
    }

    if (argc < 3) {
        printHelp();
        return 2;
    }

    const std::string component = argv[1];
    const std::string action = argv[2];

    std::string backend = "auto";
    bool backendOptionSpecified = false;
    for (int index = 3; index < argc; ++index) {
        const std::string argument = argv[index];
        std::string value;

        if (argument == "--backend") {
            if (backendOptionSpecified || index + 1 >= argc) {
                std::cerr << "--backend requires exactly one value: auto, wayland or x11.\n";
                return 2;
            }
            backendOptionSpecified = true;
            value = argv[++index];
        } else if (argument.rfind("--backend=", 0) == 0) {
            if (backendOptionSpecified) {
                std::cerr << "--backend may only be specified once.\n";
                return 2;
            }
            backendOptionSpecified = true;
            value = argument.substr(10);
        } else {
            std::cerr << "Unknown argument: " << argument << "\n";
            printHelp();
            return 2;
        }

        if (value != "auto" && value != "wayland" && value != "x11") {
            std::cerr << "Invalid backend '" << value
                      << "'. Choose auto, wayland or x11.\n";
            return 2;
        }
        backend = value;
    }

    if (component == "editor") {
        if (backendOptionSpecified) {
            std::cerr << "--backend is only available for the overlay.\n";
            return 2;
        }
        return handleEditor(action);
    }
    if (component == "overlay") {
        return handleOverlay(action, backend, backendOptionSpecified);
    }

    std::cerr << "Unknown component: " << component << "\n";
    printHelp();
    return 2;
}
