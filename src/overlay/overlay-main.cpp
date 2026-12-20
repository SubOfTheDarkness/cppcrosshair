#include "overlay-backend.hpp"
#include "ipc.hpp"
#include "config.hpp"
#include "i18n.hpp"
#include "windows/dpi-awareness.hpp"

#include <QCoreApplication>

#include <cstdlib>
#include <iostream>
#include <csignal>
#include <string>

#ifndef CPP_CROSSHAIR_HAS_X11
#define CPP_CROSSHAIR_HAS_X11 0
#endif

#ifndef CPP_CROSSHAIR_HAS_WAYLAND
#define CPP_CROSSHAIR_HAS_WAYLAND 0
#endif

#ifndef CPP_CROSSHAIR_HAS_WINDOWS
#define CPP_CROSSHAIR_HAS_WINDOWS 0
#endif

volatile std::sig_atomic_t cppcrosshairOverlayRunning = 1;

namespace {
void handleSignal(int) {
    cppcrosshairOverlayRunning = 0;
}

bool validBackend(const std::string& backend) {
    return backend == "auto" || backend == "wayland" ||
           backend == "x11" || backend == "win32";
}

void printUsage() {
    std::string usage = cppcrosshair::i18n::text("overlay.usage");
#if CPP_CROSSHAIR_HAS_WINDOWS
    const std::string linuxBackends = "auto|wayland|x11";
    const std::string windowsBackends = "auto|win32";
    const auto backendList = usage.find(linuxBackends);
    if (backendList != std::string::npos) {
        usage.replace(backendList, linuxBackends.size(), windowsBackends);
    }
#endif
    std::cerr << usage << "\n";
}

#if !CPP_CROSSHAIR_HAS_X11 || !CPP_CROSSHAIR_HAS_WAYLAND || !CPP_CROSSHAIR_HAS_WINDOWS
int backendNotBuilt(const char* backend) {
    const std::string name(backend);
    const std::string environment =
        name == "wayland" ? "WAYLAND" : name == "win32" ? "WIN32" : "X11";
    std::cerr << cppcrosshair::i18n::format(
        "overlay.backend_not_built", name, environment) << "\n";
    return 1;
}
#endif
}

int main(int argc, char* argv[]) {
    using cppcrosshair::ipc::Service;

    cppcrosshair::platform::windows::enablePerMonitorDpiAwareness();
    QCoreApplication application(argc, argv);
    cppcrosshair::i18n::installTranslations(
        application, cppcrosshair::loadConfig().language);

    // Logs are redirected to a file by the manager; flush each message promptly.
    std::cout.setf(std::ios::unitbuf);
    std::cerr.setf(std::ios::unitbuf);

    std::string backend = "auto";
    if (argc == 3 && std::string(argv[1]) == "--backend") {
        backend = argv[2];
    } else if (argc == 2 && std::string(argv[1]).rfind("--backend=", 0) == 0) {
        backend = std::string(argv[1]).substr(10);
    } else if (argc != 1) {
        printUsage();
        return 2;
    }

    if (!validBackend(backend)) {
        std::cerr << cppcrosshair::i18n::format(
            "overlay.backend.invalid", backend) << "\n";
        printUsage();
        return 2;
    }

#if !CPP_CROSSHAIR_HAS_WAYLAND
    if (backend == "wayland") {
        return backendNotBuilt("wayland");
    }
#endif
#if !CPP_CROSSHAIR_HAS_X11
    if (backend == "x11") {
        return backendNotBuilt("x11");
    }
#endif
#if !CPP_CROSSHAIR_HAS_WINDOWS
    if (backend == "win32") {
        return backendNotBuilt("win32");
    }
#endif

    cppcrosshair::ipc::InstanceLock instanceLock;
    if (!instanceLock.acquire(Service::Overlay)) {
        return 0;
    }

    std::signal(SIGTERM, handleSignal);
    std::signal(SIGINT, handleSignal);

#if CPP_CROSSHAIR_HAS_WINDOWS
    if (backend == "win32" || backend == "auto") {
        return runWin32Overlay();
    }
#endif

    const char* waylandDisplay = std::getenv("WAYLAND_DISPLAY");
    const char* xDisplay = std::getenv("DISPLAY");
    const bool hasWayland = waylandDisplay && *waylandDisplay;
    const bool hasX11 = xDisplay && *xDisplay;

    if (backend == "wayland") {
#if CPP_CROSSHAIR_HAS_WAYLAND
        if (!hasWayland) {
            std::cerr << cppcrosshair::i18n::text("overlay.wayland_display_unset") << "\n";
            return 1;
        }

        const int result = runWaylandOverlay();
        if (result == 2) {
            std::cerr << cppcrosshair::i18n::text(
                "overlay.wayland_layer_shell_unavailable") << "\n";
            return 1;
        }
        return result;
#else
        return backendNotBuilt("wayland");
#endif
    }

    if (backend == "x11") {
#if CPP_CROSSHAIR_HAS_X11
        if (!hasX11) {
            std::cerr << cppcrosshair::i18n::text("overlay.x11_display_unset") << "\n";
            return 1;
        }
        return runX11Overlay();
#else
        return backendNotBuilt("x11");
#endif
    }

#if CPP_CROSSHAIR_HAS_WAYLAND
    if (hasWayland) {
        const int result = runWaylandOverlay();
        if (result != 2) {
            return result;
        }

#if CPP_CROSSHAIR_HAS_X11
        if (hasX11) {
            std::cerr << cppcrosshair::i18n::text("overlay.fallback_x11") << "\n";
            return runX11Overlay();
        }
#endif

        std::cerr << cppcrosshair::i18n::text("overlay.no_layer_shell") << "\n";
        return 1;
    }
#endif

#if CPP_CROSSHAIR_HAS_X11
    if (hasX11) {
        return runX11Overlay();
    }
#endif

    if (hasWayland || hasX11) {
        std::cerr << cppcrosshair::i18n::text("overlay.no_matching_display") << "\n";
    } else {
        std::cerr << cppcrosshair::i18n::text("overlay.no_display") << "\n";
    }
    return 1;
}
