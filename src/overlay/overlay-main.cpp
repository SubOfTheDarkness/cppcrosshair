#include "overlay-backend.hpp"
#include "ipc.hpp"

#include <cstdlib>
#include <iostream>
#include <signal.h>
#include <unistd.h>

volatile std::sig_atomic_t cppcrosshairOverlayRunning = 1;

namespace {
void handleSignal(int) {
    cppcrosshairOverlayRunning = 0;
}
}

int main() {
    using cppcrosshair::ipc::Service;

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

    if (waylandDisplay && *waylandDisplay) {
        const int result = runWaylandOverlay();
        if (result != 2) {
            return result;
        }

        if (xDisplay && *xDisplay) {
            std::cerr << "The Wayland compositor does not expose wlr-layer-shell; "
                         "falling back to X11/XWayland.\n";
            return runX11Overlay();
        }

        std::cerr << "Native Wayland overlay requires the wlr-layer-shell protocol.\n";
        return 1;
    }

    if (xDisplay && *xDisplay) {
        return runX11Overlay();
    }

    std::cerr << "No Wayland or X11 display is available.\n";
    return 1;
}
