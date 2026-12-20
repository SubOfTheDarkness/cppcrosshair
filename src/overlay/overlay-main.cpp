#include "overlay-backend.hpp"
#include "ipc.hpp"

#include <cstdlib>
#include <iostream>
#include <signal.h>
#include <string>
#include <unistd.h>

#ifndef CPP_CROSSHAIR_HAS_X11
#define CPP_CROSSHAIR_HAS_X11 0
#endif

#ifndef CPP_CROSSHAIR_HAS_WAYLAND
#define CPP_CROSSHAIR_HAS_WAYLAND 0
#endif

volatile std::sig_atomic_t cppcrosshairOverlayRunning = 1;

namespace {
void handleSignal(int) {
    cppcrosshairOverlayRunning = 0;
}

bool validBackend(const std::string& backend) {
    return backend == "auto" || backend == "wayland" || backend == "x11";
}

void printUsage() {
    std::cerr << "Usage: cppcrosshair-overlay [--backend auto|wayland|x11]\n";
}

#if !CPP_CROSSHAIR_HAS_X11 || !CPP_CROSSHAIR_HAS_WAYLAND
int backendNotBuilt(const char* backend) {
    std::cerr << "The " << backend << " backend was not built into this package.\n"
              << "Rebuild with -DCPPCROSSHAIR_ENABLE_"
              << (std::string(backend) == "wayland" ? "WAYLAND" : "X11")
              << "=ON.\n";
    return 1;
}
#endif
}

int main(int argc, char* argv[]) {
    using cppcrosshair::ipc::Service;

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
        std::cerr << "Invalid backend '" << backend
                  << "'. Choose auto, wayland or x11.\n";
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

    cppcrosshair::ipc::InstanceLock instanceLock;
    if (!instanceLock.acquire(Service::Overlay)) {
        return 0;
    }

    struct sigaction action {};
    action.sa_handler = handleSignal;
    sigemptyset(&action.sa_mask);
    sigaction(SIGTERM, &action, nullptr);
    sigaction(SIGINT, &action, nullptr);

    const char* waylandDisplay = std::getenv("WAYLAND_DISPLAY");
    const char* xDisplay = std::getenv("DISPLAY");
    const bool hasWayland = waylandDisplay && *waylandDisplay;
    const bool hasX11 = xDisplay && *xDisplay;

    if (backend == "wayland") {
#if CPP_CROSSHAIR_HAS_WAYLAND
        if (!hasWayland) {
            std::cerr << "Wayland backend was requested, but WAYLAND_DISPLAY is not set.\n";
            return 1;
        }

        const int result = runWaylandOverlay();
        if (result == 2) {
            std::cerr << "Wayland backend was requested, but the compositor does not "
                         "provide a usable wlr-layer-shell connection.\n";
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
            std::cerr << "X11 backend was requested, but DISPLAY is not set.\n";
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
            std::cerr << "Native Wayland layer-shell is unavailable; "
                         "falling back to X11/XWayland.\n";
            return runX11Overlay();
        }
#endif

        std::cerr << "No usable Wayland layer-shell backend is available.\n";
        return 1;
    }
#endif

#if CPP_CROSSHAIR_HAS_X11
    if (hasX11) {
        return runX11Overlay();
    }
#endif

    if (hasWayland || hasX11) {
        std::cerr << "The available display connection has no matching compiled overlay backend.\n";
    } else {
        std::cerr << "No Wayland or X11 display is available.\n";
    }
    return 1;
}
