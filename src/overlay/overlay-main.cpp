#include "config.hpp"
#include "ipc.hpp"

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/shape.h>
#include <X11/xpm.h>

#include <csignal>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <vector>
#include <unistd.h>

namespace {

volatile std::sig_atomic_t running = 1;

void handleSignal(int) {
    running = 0;
}

} // namespace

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

    Display* display = XOpenDisplay(nullptr);
    if (!display) {
        std::cerr << "Cannot open the X11 display. No X11 backend is available.\n";
        return 1;
    }

    const int screen = DefaultScreen(display);
    const Window root = RootWindow(display, screen);
    const cppcrosshair::Config config = cppcrosshair::loadConfig();

    Pixmap colorPixmap = 0;
    Pixmap maskPixmap = 0;
    XpmAttributes xpmAttributes {};
    xpmAttributes.valuemask = 0;

    const int xpmResult = XpmReadFileToPixmap(
        display, root, config.xpmPath.c_str(),
        &colorPixmap, &maskPixmap, &xpmAttributes);

    if (xpmResult != XpmSuccess) {
        std::cerr << "Cannot load XPM file: " << config.xpmPath << "\n";
        XCloseDisplay(display);
        return 1;
    }

    Window dummyWindow = 0;
    int dummyX = 0;
    int dummyY = 0;
    unsigned int width = 0;
    unsigned int height = 0;
    unsigned int dummyBorder = 0;
    unsigned int dummyDepth = 0;

    if (!XGetGeometry(display, colorPixmap, &dummyWindow, &dummyX, &dummyY,
                      &width, &height, &dummyBorder, &dummyDepth) ||
        width == 0 || height == 0) {
        std::cerr << "The crosshair image has invalid dimensions.\n";
        XFreePixmap(display, colorPixmap);
        if (maskPixmap) XFreePixmap(display, maskPixmap);
        XCloseDisplay(display);
        return 1;
    }

    XVisualInfo visualInfo {};
    bool hasArgbVisual =
        XMatchVisualInfo(display, screen, 32, TrueColor, &visualInfo) != 0;
    if (!hasArgbVisual &&
        !XMatchVisualInfo(display, screen, DefaultDepth(display, screen),
                          TrueColor, &visualInfo)) {
        std::cerr << "Cannot find a compatible X11 visual.\n";
        XFreePixmap(display, colorPixmap);
        if (maskPixmap) XFreePixmap(display, maskPixmap);
        XCloseDisplay(display);
        return 1;
    }

    const int screenWidth = DisplayWidth(display, screen);
    const int screenHeight = DisplayHeight(display, screen);
    const int x = ((screenWidth - static_cast<int>(width)) / 2) + config.offsetX;
    const int y = ((screenHeight - static_cast<int>(height)) / 2) + config.offsetY;

    XSetWindowAttributes attributes {};
    attributes.colormap = XCreateColormap(
        display, root, visualInfo.visual, AllocNone);
    attributes.background_pixel = 0;
    attributes.border_pixel = 0;
    attributes.override_redirect = True;

    const Window window = XCreateWindow(
        display, root, x, y, width, height, 0,
        visualInfo.depth, InputOutput, visualInfo.visual,
        CWColormap | CWBackPixel | CWBorderPixel | CWOverrideRedirect,
        &attributes);

    XClassHint* classHint = XAllocClassHint();
    if (classHint) {
        classHint->res_name = const_cast<char*>("cppcrosshair-overlay");
        classHint->res_class = const_cast<char*>("CppCrosshair");
        XSetClassHint(display, window, classHint);
        XFree(classHint);
    }

    if (hasArgbVisual) {
        XImage* colorImage = XGetImage(
            display, colorPixmap, 0, 0, width, height, AllPlanes, ZPixmap);
        XImage* maskImage = maskPixmap
            ? XGetImage(display, maskPixmap, 0, 0, width, height, AllPlanes, ZPixmap)
            : nullptr;

        if (!colorImage) {
            std::cerr << "Cannot read the crosshair image pixels.\n";
            XDestroyWindow(display, window);
            XFreeColormap(display, attributes.colormap);
            XFreePixmap(display, colorPixmap);
            if (maskPixmap) XFreePixmap(display, maskPixmap);
            XCloseDisplay(display);
            return 1;
        }

        std::vector<std::uint32_t> argbBuffer(
            static_cast<std::size_t>(width) * height, 0x00000000u);

        for (unsigned int py = 0; py < height; ++py) {
            for (unsigned int px = 0; px < width; ++px) {
                const bool opaque = !maskImage || XGetPixel(maskImage, px, py) != 0;
                if (opaque) {
                    const std::uint32_t rgb =
                        static_cast<std::uint32_t>(XGetPixel(colorImage, px, py)) &
                        0x00FFFFFFu;
                    argbBuffer[static_cast<std::size_t>(py) * width + px] =
                        0xFF000000u | rgb;
                }
            }
        }

        XDestroyImage(colorImage);
        if (maskImage) XDestroyImage(maskImage);

        Pixmap argbPixmap = XCreatePixmap(display, window, width, height, 32);
        GC graphicsContext = XCreateGC(display, argbPixmap, 0, nullptr);
        char* imageData = static_cast<char*>(
            std::malloc(argbBuffer.size() * sizeof(std::uint32_t)));

        if (!imageData) {
            std::cerr << "Cannot allocate the transparent image buffer.\n";
            XFreeGC(display, graphicsContext);
            XFreePixmap(display, argbPixmap);
            XDestroyWindow(display, window);
            XFreeColormap(display, attributes.colormap);
            XFreePixmap(display, colorPixmap);
            if (maskPixmap) XFreePixmap(display, maskPixmap);
            XCloseDisplay(display);
            return 1;
        }

        std::memcpy(imageData, argbBuffer.data(),
                    argbBuffer.size() * sizeof(std::uint32_t));

        XImage* argbImage = XCreateImage(
            display, visualInfo.visual, 32, ZPixmap, 0, imageData,
            width, height, 32, 0);

        if (!argbImage) {
            std::free(imageData);
            XFreeGC(display, graphicsContext);
            XFreePixmap(display, argbPixmap);
            XDestroyWindow(display, window);
            XFreeColormap(display, attributes.colormap);
            XFreePixmap(display, colorPixmap);
            if (maskPixmap) XFreePixmap(display, maskPixmap);
            XCloseDisplay(display);
            return 1;
        }

        XPutImage(display, argbPixmap, graphicsContext, argbImage,
                  0, 0, 0, 0, width, height);
        XSetWindowBackgroundPixmap(display, window, argbPixmap);

        XDestroyImage(argbImage);
        XFreeGC(display, graphicsContext);
        XFreePixmap(display, argbPixmap);
    } else {
        XSetWindowBackgroundPixmap(display, window, colorPixmap);
        if (maskPixmap) {
            XShapeCombineMask(
                display, window, ShapeBounding, 0, 0, maskPixmap, ShapeSet);
        }
    }

    Region emptyInputRegion = XCreateRegion();
    XShapeCombineRegion(
        display, window, ShapeInput, 0, 0, emptyInputRegion, ShapeSet);
    XDestroyRegion(emptyInputRegion);

    XMapWindow(display, window);
    XFlush(display);

    XFreePixmap(display, colorPixmap);
    if (maskPixmap) XFreePixmap(display, maskPixmap);

    const int server = cppcrosshair::ipc::createServer(Service::Overlay);
    if (server < 0) {
        std::cerr << "Cannot create the overlay control socket.\n";
        XDestroyWindow(display, window);
        XFreeColormap(display, attributes.colormap);
        XCloseDisplay(display);
        return 1;
    }

    bool visible = true;
    while (running) {
        while (XPending(display) > 0) {
            XEvent event {};
            XNextEvent(display, &event);
        }

        while (cppcrosshair::ipc::serveOne(
            server, 0, [&](const std::string& command) -> std::string {
                if (command == "STATUS" || command == "PING") {
                    return std::string("OK running ") +
                           (visible ? "visible" : "hidden");
                }

                if (command == "SHOW") {
                    if (!visible) {
                        XMapWindow(display, window);
                        XFlush(display);
                        visible = true;
                    }
                    return "OK visible";
                }

                if (command == "HIDE") {
                    if (visible) {
                        XUnmapWindow(display, window);
                        XFlush(display);
                        visible = false;
                    }
                    return "OK hidden";
                }

                if (command == "TOGGLE") {
                    if (visible) {
                        XUnmapWindow(display, window);
                        visible = false;
                    } else {
                        XMapWindow(display, window);
                        visible = true;
                    }
                    XFlush(display);
                    return std::string("OK ") + (visible ? "visible" : "hidden");
                }

                if (command == "STOP") {
                    running = 0;
                    return "OK stopping";
                }

                return "ERR unknown command";
            })) {
        }

        usleep(10000);
    }

    cppcrosshair::ipc::closeServer(Service::Overlay, server);
    XDestroyWindow(display, window);
    XFreeColormap(display, attributes.colormap);
    XCloseDisplay(display);
    return 0;
}
