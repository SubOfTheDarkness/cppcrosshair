#include "overlay-backend.hpp"
#include "config.hpp"
#include "ipc.hpp"
#include "i18n.hpp"

#include <QCoreApplication>

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/shape.h>
#include <X11/extensions/Xrender.h>
#include <X11/xpm.h>

#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <unistd.h>

namespace {

unsigned int channelFromPixel(unsigned long pixel, unsigned long mask) {
    if (mask == 0) return 0;
    unsigned int shift = 0;
    while (((mask >> shift) & 1UL) == 0UL) ++shift;
    const unsigned long maximum = mask >> shift;
    const unsigned long value = (pixel & mask) >> shift;
    return static_cast<unsigned int>((value * 255UL + maximum / 2UL) / maximum);
}

unsigned long channelToPixel(unsigned int channel, unsigned long mask) {
    if (mask == 0) return 0;
    unsigned int shift = 0;
    while (((mask >> shift) & 1UL) == 0UL) ++shift;
    const unsigned long maximum = mask >> shift;
    const unsigned long value =
        (static_cast<unsigned long>(channel) * maximum + 127UL) / 255UL;
    return (value << shift) & mask;
}

void releaseXpm(Display* display, Pixmap colorPixmap, Pixmap maskPixmap) {
    if (colorPixmap) XFreePixmap(display, colorPixmap);
    if (maskPixmap) XFreePixmap(display, maskPixmap);
}

} // namespace

int runX11Overlay() {
    using cppcrosshair::ipc::Service;

    Display* display = XOpenDisplay(nullptr);
    if (!display) {
        std::cerr << cppcrosshair::i18n::text("x11.open_display") << "\n";
        return 1;
    }

    int shapeEventBase = 0;
    int shapeErrorBase = 0;
    int shapeMajor = 0;
    int shapeMinor = 0;
    if (!XShapeQueryExtension(display, &shapeEventBase, &shapeErrorBase) ||
        !XShapeQueryVersion(display, &shapeMajor, &shapeMinor) ||
        shapeMajor < 1 || (shapeMajor == 1 && shapeMinor < 1)) {
        std::cerr << cppcrosshair::i18n::text("x11.shape_extension") << "\n";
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
        std::cerr << cppcrosshair::i18n::format("x11.load_xpm", config.xpmPath) << "\n";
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
        std::cerr << cppcrosshair::i18n::text("x11.invalid_dimensions") << "\n";
        releaseXpm(display, colorPixmap, maskPixmap);
        XCloseDisplay(display);
        return 1;
    }

    XVisualInfo visualInfo {};
    bool hasArgbVisual = false;
    XRenderPictFormat* argbFormat = nullptr;

    XVisualInfo visualTemplate {};
    visualTemplate.screen = screen;
    visualTemplate.depth = 32;
    visualTemplate.c_class = TrueColor;
    int visualCount = 0;
    XVisualInfo* visuals = XGetVisualInfo(
        display, VisualScreenMask | VisualDepthMask | VisualClassMask,
        &visualTemplate, &visualCount);
    if (visuals) {
        for (int index = 0; index < visualCount; ++index) {
            XRenderPictFormat* format =
                XRenderFindVisualFormat(display, visuals[index].visual);
            if (format && format->type == PictTypeDirect &&
                format->direct.alphaMask != 0) {
                visualInfo = visuals[index];
                argbFormat = format;
                hasArgbVisual = true;
                break;
            }
        }
        XFree(visuals);
    }

    if (!hasArgbVisual &&
        !XMatchVisualInfo(display, screen, DefaultDepth(display, screen),
                          TrueColor, &visualInfo)) {
        std::cerr << cppcrosshair::i18n::text("x11.no_visual") << "\n";
        releaseXpm(display, colorPixmap, maskPixmap);
        XCloseDisplay(display);
        return 1;
    }

    const int x = ((DisplayWidth(display, screen) - static_cast<int>(width)) / 2)
                  + config.offsetX;
    const int y = ((DisplayHeight(display, screen) - static_cast<int>(height)) / 2)
                  + config.offsetY;

    XSetWindowAttributes attributes {};
    attributes.colormap = XCreateColormap(
        display, root, visualInfo.visual, AllocNone);
    attributes.background_pixel = 0;
    attributes.border_pixel = 0;
    attributes.override_redirect = True;

    if (!attributes.colormap) {
        std::cerr << cppcrosshair::i18n::text("x11.create_colormap") << "\n";
        releaseXpm(display, colorPixmap, maskPixmap);
        XCloseDisplay(display);
        return 1;
    }

    const Window window = XCreateWindow(
        display, root, x, y, width, height, 0,
        visualInfo.depth, InputOutput, visualInfo.visual,
        CWColormap | CWBackPixel | CWBorderPixel | CWOverrideRedirect,
        &attributes);
    if (window == 0) {
        std::cerr << cppcrosshair::i18n::text("x11.create_window") << "\n";
        XFreeColormap(display, attributes.colormap);
        releaseXpm(display, colorPixmap, maskPixmap);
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

    if (hasArgbVisual) {
        XImage* colorImage = XGetImage(
            display, colorPixmap, 0, 0, width, height, AllPlanes, ZPixmap);
        XImage* maskImage = maskPixmap
            ? XGetImage(display, maskPixmap, 0, 0, width, height, AllPlanes, ZPixmap)
            : nullptr;

        if (!colorImage || (maskPixmap && !maskImage)) {
            std::cerr << cppcrosshair::i18n::text("x11.read_pixels") << "\n";
            if (colorImage) XDestroyImage(colorImage);
            if (maskImage) XDestroyImage(maskImage);
            XDestroyWindow(display, window);
            XFreeColormap(display, attributes.colormap);
            releaseXpm(display, colorPixmap, maskPixmap);
            XCloseDisplay(display);
            return 1;
        }

        XImage* argbImage = XCreateImage(
            display, visualInfo.visual, visualInfo.depth, ZPixmap,
            0, nullptr, width, height, 32, 0);
        if (!argbImage) {
            std::cerr << cppcrosshair::i18n::text("x11.create_argb_image") << "\n";
            XDestroyImage(colorImage);
            if (maskImage) XDestroyImage(maskImage);
            XDestroyWindow(display, window);
            XFreeColormap(display, attributes.colormap);
            releaseXpm(display, colorPixmap, maskPixmap);
            XCloseDisplay(display);
            return 1;
        }

        argbImage->data = static_cast<char*>(
            std::calloc(static_cast<std::size_t>(height),
                        static_cast<std::size_t>(argbImage->bytes_per_line)));
        if (!argbImage->data) {
            std::cerr << cppcrosshair::i18n::text("x11.allocate_argb_buffer") << "\n";
            XDestroyImage(argbImage);
            XDestroyImage(colorImage);
            if (maskImage) XDestroyImage(maskImage);
            XDestroyWindow(display, window);
            XFreeColormap(display, attributes.colormap);
            releaseXpm(display, colorPixmap, maskPixmap);
            XCloseDisplay(display);
            return 1;
        }

        const Visual* sourceVisual = DefaultVisual(display, screen);
        const unsigned long alphaMask =
            static_cast<unsigned long>(argbFormat->direct.alphaMask)
            << argbFormat->direct.alpha;

        for (unsigned int py = 0; py < height; ++py) {
            for (unsigned int px = 0; px < width; ++px) {
                if (maskImage && XGetPixel(maskImage, px, py) == 0) {
                    XPutPixel(argbImage, px, py, 0);
                    continue;
                }

                const unsigned long sourcePixel = XGetPixel(colorImage, px, py);
                const unsigned int red =
                    channelFromPixel(sourcePixel, sourceVisual->red_mask);
                const unsigned int green =
                    channelFromPixel(sourcePixel, sourceVisual->green_mask);
                const unsigned int blue =
                    channelFromPixel(sourcePixel, sourceVisual->blue_mask);

                const unsigned long argbPixel =
                    alphaMask |
                    channelToPixel(red, visualInfo.red_mask) |
                    channelToPixel(green, visualInfo.green_mask) |
                    channelToPixel(blue, visualInfo.blue_mask);
                XPutPixel(argbImage, px, py, argbPixel);
            }
        }

        XDestroyImage(colorImage);
        if (maskImage) XDestroyImage(maskImage);

        const Pixmap argbPixmap = XCreatePixmap(
            display, window, width, height, visualInfo.depth);
        if (!argbPixmap) {
            std::cerr << cppcrosshair::i18n::text("x11.create_argb_pixmap") << "\n";
            XDestroyImage(argbImage);
            XDestroyWindow(display, window);
            XFreeColormap(display, attributes.colormap);
            releaseXpm(display, colorPixmap, maskPixmap);
            XCloseDisplay(display);
            return 1;
        }

        GC graphicsContext = XCreateGC(display, argbPixmap, 0, nullptr);
        if (!graphicsContext) {
            std::cerr << cppcrosshair::i18n::text("x11.create_gc") << "\n";
            XFreePixmap(display, argbPixmap);
            XDestroyImage(argbImage);
            XDestroyWindow(display, window);
            XFreeColormap(display, attributes.colormap);
            releaseXpm(display, colorPixmap, maskPixmap);
            XCloseDisplay(display);
            return 1;
        }

        XPutImage(display, argbPixmap, graphicsContext, argbImage,
                  0, 0, 0, 0, width, height);
        XSetWindowBackgroundPixmap(display, window, argbPixmap);

        XFreeGC(display, graphicsContext);
        XFreePixmap(display, argbPixmap);
        XDestroyImage(argbImage);
    } else {
        // Keep a ShapeBounding fallback for X servers without an ARGB visual.
        XSetWindowBackgroundPixmap(display, window, colorPixmap);
    }

    // ShapeBounding is useful even with ARGB: it avoids keeping transparent
    // parts of the XPM canvas in the window on X servers with limited alpha
    // compositing support.
    if (maskPixmap) {
        XShapeCombineMask(
            display, window, ShapeBounding, 0, 0, maskPixmap, ShapeSet);
    }

    // The overlay must never intercept mouse input, regardless of visual mode.
    Region emptyInputRegion = XCreateRegion();
    XShapeCombineRegion(
        display, window, ShapeInput, 0, 0, emptyInputRegion, ShapeSet);
    XDestroyRegion(emptyInputRegion);

    XMapWindow(display, window);
    XFlush(display);

    releaseXpm(display, colorPixmap, maskPixmap);

    const int server = cppcrosshair::ipc::createServer(Service::Overlay);
    if (server < 0) {
        std::cerr << cppcrosshair::i18n::text("x11.create_socket") << "\n";
        XDestroyWindow(display, window);
        XFreeColormap(display, attributes.colormap);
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
                if (command == "RELOAD_LANGUAGE") {
                    if (auto* application = QCoreApplication::instance()) {
                        cppcrosshair::i18n::installTranslations(
                            *application, cppcrosshair::loadConfig().language);
                        return "OK language reloaded";
                    }
                    return "ERR translation app unavailable";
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
    XFreeColormap(display, attributes.colormap);
    XCloseDisplay(display);
    return 0;
}
