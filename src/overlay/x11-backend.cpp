#include "overlay-backend.hpp"
#include "config.hpp"
#include "ipc.hpp"

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/shape.h>
#include <X11/xpm.h>

#include <iostream>
#include <unistd.h>

int runX11Overlay() {
    using cppcrosshair::ipc::Service;

    Display* display = XOpenDisplay(nullptr);
    if (!display) {
        std::cerr << "Cannot open the X11 display.\n";
        return 1;
    }

    int shapeEventBase = 0;
    int shapeErrorBase = 0;
    int shapeMajor = 0;
    int shapeMinor = 0;
    if (!XShapeQueryExtension(display, &shapeEventBase, &shapeErrorBase) ||
        !XShapeQueryVersion(display, &shapeMajor, &shapeMinor) ||
        shapeMajor < 1 || (shapeMajor == 1 && shapeMinor < 1)) {
        std::cerr << "The X11 server does not support the Shape input-region extension.\n";
        XCloseDisplay(display);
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

    const int x = ((DisplayWidth(display, screen) - static_cast<int>(width)) / 2)
                  + config.offsetX;
    const int y = ((DisplayHeight(display, screen) - static_cast<int>(height)) / 2)
                  + config.offsetY;

    XSetWindowAttributes attributes {};
    attributes.background_pixmap = colorPixmap;
    attributes.override_redirect = True;

    const Window window = XCreateWindow(
        display, root, x, y, width, height, 0,
        CopyFromParent, InputOutput, CopyFromParent,
        CWBackPixmap | CWOverrideRedirect, &attributes);
    if (window == 0) {
        std::cerr << "Cannot create the X11 overlay window.\n";
        XFreePixmap(display, colorPixmap);
        if (maskPixmap) XFreePixmap(display, maskPixmap);
        XCloseDisplay(display);
        return 1;
    }

    XClassHint* classHint = XAllocClassHint();
    if (classHint) {
        classHint->res_name = const_cast<char*>("cppcrosshair-overlay");
        classHint->res_class = const_cast<char*>("CppCrosshair");
        XSetClassHint(display, window, classHint);
        XFree(classHint);
    }

    // ShapeBounding clips fully transparent XPM pixels without relying on an
    // implementation-specific 32-bit ARGB visual.
    if (maskPixmap) {
        XShapeCombineMask(display, window, ShapeBounding, 0, 0, maskPixmap, ShapeSet);
    }

    // An empty ShapeInput region makes the entire overlay click-through.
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
        XCloseDisplay(display);
        return 1;
    }

    bool visible = true;
    while (cppcrosshairOverlayRunning) {
        while (XPending(display) > 0) {
            XEvent event {};
            XNextEvent(display, &event);
        }

        cppcrosshair::ipc::serveOne(
            server, 0, [&](const std::string& command) -> std::string {
                if (command == "STATUS" || command == "PING") {
                    return std::string("OK running backend=x11 ") +
                           (visible ? "visible" : "hidden");
                }
                if (command == "SHOW" || command == "HIDE" || command == "TOGGLE") {
                    if (command == "SHOW") visible = true;
                    else if (command == "HIDE") visible = false;
                    else visible = !visible;

                    if (visible) XMapWindow(display, window);
                    else XUnmapWindow(display, window);
                    XFlush(display);
                    return std::string("OK ") + (visible ? "visible" : "hidden");
                }
                if (command == "STOP") {
                    cppcrosshairOverlayRunning = 0;
                    return "OK stopping";
                }
                return "ERR unknown command";
            });

        usleep(10000);
    }

    cppcrosshair::ipc::closeServer(Service::Overlay, server);
    XDestroyWindow(display, window);
    XCloseDisplay(display);
    return 0;
}
