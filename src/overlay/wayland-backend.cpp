#include "overlay-backend.hpp"
#include "config.hpp"
#include "ipc.hpp"
#include "i18n.hpp"
#include "wlr-layer-shell-unstable-v1-client-protocol.h"

#include <QImage>
#include <QCoreApplication>
#include <QPainter>
#include <QString>

#include <wayland-client.h>

#include <algorithm>
#include <cerrno>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <memory>
#include <poll.h>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <vector>

namespace {

struct OutputInfo {
    wl_output* output = nullptr;
    int width = 0;
    int height = 0;
    int scale = 1;
    int transform = WL_OUTPUT_TRANSFORM_NORMAL;
};

struct RegistryState {
    wl_compositor* compositor = nullptr;
    uint32_t compositorVersion = 0;
    wl_shm* shm = nullptr;
    zwlr_layer_shell_v1* layerShell = nullptr;
    std::vector<std::unique_ptr<OutputInfo>> outputs;
};

struct BufferMemory {
    void* address = MAP_FAILED;
    std::size_t size = 0;
};

struct OutputSurface {
    wl_surface* surface = nullptr;
    zwlr_layer_surface_v1* layerSurface = nullptr;
    int logicalWidth = 0;
    int logicalHeight = 0;
    int scale = 1;
    bool configured = false;
    bool rendered = false;
    bool* visible = nullptr;
    wl_shm* shm = nullptr;
    const QImage* image = nullptr;
    int offsetX = 0;
    int offsetY = 0;
};

void bufferReleased(void* data, wl_buffer* buffer) {
    auto* memory = static_cast<BufferMemory*>(data);
    wl_buffer_destroy(buffer);
    if (memory->address != MAP_FAILED) {
        munmap(memory->address, memory->size);
    }
    delete memory;
}

const wl_buffer_listener bufferListener = {bufferReleased};

bool attachBuffer(OutputSurface& state) {
    if (!state.configured || !state.surface || !state.shm) {
        return false;
    }

    const int bufferWidth = state.logicalWidth * state.scale;
    const int bufferHeight = state.logicalHeight * state.scale;
    if (bufferWidth <= 0 || bufferHeight <= 0 ||
        bufferWidth > 16384 || bufferHeight > 16384) {
        std::cerr << cppcrosshair::i18n::text("wayland.unsupported_output") << "\n";
        return false;
    }

    const int stride = bufferWidth * 4;
    const std::size_t bytes = static_cast<std::size_t>(stride) * bufferHeight;
    const int fd = memfd_create("cppcrosshair-overlay", MFD_CLOEXEC);
    if (fd < 0 || ftruncate(fd, static_cast<off_t>(bytes)) != 0) {
        if (fd >= 0) close(fd);
        std::cerr << cppcrosshair::i18n::format(
            "wayland.allocate_buffer", std::string(std::strerror(errno))) << "\n";
        return false;
    }

    void* mapping = mmap(nullptr, bytes, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (mapping == MAP_FAILED) {
        close(fd);
        std::cerr << cppcrosshair::i18n::text("wayland.map_buffer") << "\n";
        return false;
    }

    QImage canvas(static_cast<uchar*>(mapping), bufferWidth, bufferHeight,
                  stride, QImage::Format_ARGB32_Premultiplied);
    canvas.fill(Qt::transparent);

    if (*state.visible && state.image && !state.image->isNull()) {
        QPainter painter(&canvas);
        const int x = (bufferWidth - state.image->width()) / 2 + state.offsetX * state.scale;
        const int y = (bufferHeight - state.image->height()) / 2 + state.offsetY * state.scale;
        painter.drawImage(x, y, *state.image);
        painter.end();
    }

    wl_shm_pool* pool = wl_shm_create_pool(state.shm, fd, static_cast<int32_t>(bytes));
    close(fd);
    if (!pool) {
        munmap(mapping, bytes);
        std::cerr << cppcrosshair::i18n::text("wayland.create_pool") << "\n";
        return false;
    }

    wl_buffer* buffer = wl_shm_pool_create_buffer(
        pool, 0, bufferWidth, bufferHeight, stride, WL_SHM_FORMAT_ARGB8888);
    wl_shm_pool_destroy(pool);
    if (!buffer) {
        munmap(mapping, bytes);
        std::cerr << cppcrosshair::i18n::text("wayland.create_buffer") << "\n";
        return false;
    }

    auto* memory = new BufferMemory{mapping, bytes};
    wl_buffer_add_listener(buffer, &bufferListener, memory);

    wl_surface_set_buffer_scale(state.surface, state.scale);
    wl_surface_attach(state.surface, buffer, 0, 0);
    wl_surface_damage(state.surface, 0, 0, state.logicalWidth, state.logicalHeight);
    wl_surface_commit(state.surface);
    return true;
}

void layerConfigured(void* data, zwlr_layer_surface_v1* layer,
                     uint32_t serial, uint32_t width, uint32_t height) {
    auto* state = static_cast<OutputSurface*>(data);
    zwlr_layer_surface_v1_ack_configure(layer, serial);
    if (width > 0) state->logicalWidth = static_cast<int>(width);
    if (height > 0) state->logicalHeight = static_cast<int>(height);
    state->configured = true;
    state->rendered = attachBuffer(*state);
    if (!state->rendered) {
        std::cerr << cppcrosshair::i18n::text("wayland.render_surface") << "\n";
    }
}

void layerClosed(void*, zwlr_layer_surface_v1*) {
    cppcrosshairOverlayRunning = 0;
}

const zwlr_layer_surface_v1_listener layerSurfaceListener = {
    layerConfigured,
    layerClosed
};

void outputGeometry(void* data, wl_output*, int32_t, int32_t, int32_t,
                    int32_t, int32_t, const char*, const char*, int32_t transform) {
    static_cast<OutputInfo*>(data)->transform = transform;
}

void outputMode(void* data, wl_output*, uint32_t flags,
                int32_t width, int32_t height, int32_t) {
    if (flags & WL_OUTPUT_MODE_CURRENT) {
        auto* output = static_cast<OutputInfo*>(data);
        output->width = width;
        output->height = height;
    }
}

void outputDone(void*, wl_output*) {}
void outputName(void*, wl_output*, const char*) {}
void outputDescription(void*, wl_output*, const char*) {}

void outputScale(void* data, wl_output*, int32_t scale) {
    static_cast<OutputInfo*>(data)->scale = std::max(1, scale);
}

const wl_output_listener outputListener = {
    outputGeometry,
    outputMode,
    outputDone,
    outputScale,
    outputName,
    outputDescription
};

void registryGlobal(void* data, wl_registry* registry, uint32_t name,
                    const char* interface, uint32_t version) {
    auto* state = static_cast<RegistryState*>(data);

    if (std::strcmp(interface, wl_compositor_interface.name) == 0) {
        state->compositorVersion = std::min(version, 4u);
        state->compositor = static_cast<wl_compositor*>(
            wl_registry_bind(registry, name, &wl_compositor_interface,
                             state->compositorVersion));
    } else if (std::strcmp(interface, wl_shm_interface.name) == 0) {
        state->shm = static_cast<wl_shm*>(
            wl_registry_bind(registry, name, &wl_shm_interface, 1));
    } else if (std::strcmp(interface, zwlr_layer_shell_v1_interface.name) == 0) {
        state->layerShell = static_cast<zwlr_layer_shell_v1*>(
            wl_registry_bind(registry, name, &zwlr_layer_shell_v1_interface,
                             std::min(version, 5u)));
    } else if (std::strcmp(interface, wl_output_interface.name) == 0) {
        auto output = std::make_unique<OutputInfo>();
        output->output = static_cast<wl_output*>(
            wl_registry_bind(registry, name, &wl_output_interface,
                             std::min(version, 4u)));
        wl_output_add_listener(output->output, &outputListener, output.get());
        state->outputs.push_back(std::move(output));
    }
}

void registryGlobalRemove(void*, wl_registry*, uint32_t) {}

const wl_registry_listener registryListener = {
    registryGlobal,
    registryGlobalRemove
};

void destroyOutputSurface(OutputSurface& state) {
    if (state.layerSurface) {
        zwlr_layer_surface_v1_destroy(state.layerSurface);
        state.layerSurface = nullptr;
    }
    if (state.surface) {
        wl_surface_destroy(state.surface);
        state.surface = nullptr;
    }
}

} // namespace

int runWaylandOverlay() {
    using cppcrosshair::ipc::Service;

    wl_display* display = wl_display_connect(nullptr);
    if (!display) {
        std::cerr << cppcrosshair::i18n::text("wayland.connect_display") << "\n";
        return 2;
    }

    RegistryState registry;
    wl_registry* waylandRegistry = wl_display_get_registry(display);
    wl_registry_add_listener(waylandRegistry, &registryListener, &registry);

    if (wl_display_roundtrip(display) < 0) {
        std::cerr << cppcrosshair::i18n::text("wayland.read_registry") << "\n";
        wl_display_disconnect(display);
        return 1;
    }

    if (!registry.layerShell) {
        wl_registry_destroy(waylandRegistry);
        wl_display_disconnect(display);
        return 2;
    }
    if (!registry.compositor || !registry.shm) {
        std::cerr << cppcrosshair::i18n::text("wayland.required_protocols") << "\n";
        if (registry.layerShell) zwlr_layer_shell_v1_destroy(registry.layerShell);
        if (registry.shm) wl_shm_destroy(registry.shm);
        if (registry.compositor) wl_compositor_destroy(registry.compositor);
        for (auto& output : registry.outputs) wl_output_destroy(output->output);
        wl_registry_destroy(waylandRegistry);
        wl_display_disconnect(display);
        return 1;
    }

    // The first roundtrip discovers registry globals. wl_output objects are
    // bound from inside registryGlobal(), so their initial mode/scale events
    // are sent only after that roundtrip's sync request has completed.
    // Wait for those events before reading OutputInfo dimensions below.
    if (wl_display_roundtrip(display) < 0) {
        std::cerr << cppcrosshair::i18n::text("wayland.read_output") << "\n";
        for (auto& output : registry.outputs) wl_output_destroy(output->output);
        zwlr_layer_shell_v1_destroy(registry.layerShell);
        wl_shm_destroy(registry.shm);
        wl_compositor_destroy(registry.compositor);
        wl_registry_destroy(waylandRegistry);
        wl_display_disconnect(display);
        return 1;
    }

    const cppcrosshair::Config config = cppcrosshair::loadConfig();
    const QImage image(QString::fromStdString(config.xpmPath));
    if (image.isNull()) {
        std::cerr << cppcrosshair::i18n::format("wayland.load_image", config.xpmPath) << "\n";
        for (auto& output : registry.outputs) wl_output_destroy(output->output);
        zwlr_layer_shell_v1_destroy(registry.layerShell);
        wl_shm_destroy(registry.shm);
        wl_compositor_destroy(registry.compositor);
        wl_registry_destroy(waylandRegistry);
        wl_display_disconnect(display);
        return 1;
    }

    bool visible = true;
    std::vector<OutputSurface> surfaces;
    surfaces.reserve(registry.outputs.size());

    for (const auto& output : registry.outputs) {
        if (output->width <= 0 || output->height <= 0) {
            continue;
        }

        int pixelWidth = output->width;
        int pixelHeight = output->height;
        if (output->transform == WL_OUTPUT_TRANSFORM_90 ||
            output->transform == WL_OUTPUT_TRANSFORM_270 ||
            output->transform == WL_OUTPUT_TRANSFORM_FLIPPED_90 ||
            output->transform == WL_OUTPUT_TRANSFORM_FLIPPED_270) {
            std::swap(pixelWidth, pixelHeight);
        }

        OutputSurface state;
        state.surface = wl_compositor_create_surface(registry.compositor);
        state.scale = output->scale;
        if (state.scale > 1 && registry.compositorVersion < 3) {
            std::cerr << "The compositor does not support buffer scaling; "
                         "using 1:1 output coordinates.\n";
            state.scale = 1;
        }
        state.logicalWidth = std::max(1, pixelWidth / state.scale);
        state.logicalHeight = std::max(1, pixelHeight / state.scale);
        state.visible = &visible;
        state.shm = registry.shm;
        state.image = &image;
        state.offsetX = config.offsetX;
        state.offsetY = config.offsetY;

        if (!state.surface) {
            std::cerr << cppcrosshair::i18n::text("wayland.create_surface") << "\n";
            continue;
        }

        state.layerSurface = zwlr_layer_shell_v1_get_layer_surface(
            registry.layerShell, state.surface, output->output,
            ZWLR_LAYER_SHELL_V1_LAYER_OVERLAY, "cppcrosshair");
        if (!state.layerSurface) {
            wl_surface_destroy(state.surface);
            continue;
        }

        zwlr_layer_surface_v1_set_size(
            state.layerSurface, state.logicalWidth, state.logicalHeight);
        zwlr_layer_surface_v1_set_anchor(
            state.layerSurface,
            ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP |
            ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM |
            ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT |
            ZWLR_LAYER_SURFACE_V1_ANCHOR_RIGHT);
        zwlr_layer_surface_v1_set_exclusive_zone(state.layerSurface, -1);
        zwlr_layer_surface_v1_set_keyboard_interactivity(
            state.layerSurface, ZWLR_LAYER_SURFACE_V1_KEYBOARD_INTERACTIVITY_NONE);

        wl_region* emptyRegion = wl_compositor_create_region(registry.compositor);
        wl_surface_set_input_region(state.surface, emptyRegion);
        wl_region_destroy(emptyRegion);

        wl_surface_commit(state.surface);
        surfaces.push_back(state);
        zwlr_layer_surface_v1_add_listener(
            surfaces.back().layerSurface, &layerSurfaceListener, &surfaces.back());
    }

    if (surfaces.empty() || wl_display_roundtrip(display) < 0) {
        std::cerr << cppcrosshair::i18n::text("wayland.no_outputs") << "\n";
        for (auto& surface : surfaces) destroyOutputSurface(surface);
        for (auto& output : registry.outputs) wl_output_destroy(output->output);
        zwlr_layer_shell_v1_destroy(registry.layerShell);
        wl_shm_destroy(registry.shm);
        wl_compositor_destroy(registry.compositor);
        wl_registry_destroy(waylandRegistry);
        wl_display_disconnect(display);
        return 1;
    }

    for (const auto& surface : surfaces) {
        if (!surface.configured || !surface.rendered) {
            std::cerr << cppcrosshair::i18n::text("wayland.configure_surface") << "\n";
            for (auto& item : surfaces) destroyOutputSurface(item);
            for (auto& output : registry.outputs) wl_output_destroy(output->output);
            zwlr_layer_shell_v1_destroy(registry.layerShell);
            wl_shm_destroy(registry.shm);
            wl_compositor_destroy(registry.compositor);
            wl_registry_destroy(waylandRegistry);
            wl_display_disconnect(display);
            return 1;
        }
    }

    const int server = cppcrosshair::ipc::createServer(Service::Overlay);
    if (server < 0) {
        std::cerr << cppcrosshair::i18n::text("wayland.create_socket") << "\n";
        for (auto& surface : surfaces) destroyOutputSurface(surface);
        for (auto& output : registry.outputs) wl_output_destroy(output->output);
        zwlr_layer_shell_v1_destroy(registry.layerShell);
        wl_shm_destroy(registry.shm);
        wl_compositor_destroy(registry.compositor);
        wl_registry_destroy(waylandRegistry);
        wl_display_disconnect(display);
        return 1;
    }

    const int waylandFd = wl_display_get_fd(display);
    while (cppcrosshairOverlayRunning) {
        wl_display_dispatch_pending(display);
        wl_display_flush(display);

        pollfd descriptors[2] = {
            {server, POLLIN, 0},
            {waylandFd, POLLIN, 0}
        };
        const int ready = poll(descriptors, 2, 20);
        if (ready < 0 && errno != EINTR) {
            break;
        }

        if (descriptors[1].revents & (POLLERR | POLLHUP | POLLNVAL)) {
            break;
        }
        if (descriptors[1].revents & POLLIN) {
            if (wl_display_dispatch(display) < 0) {
                break;
            }
        }

        if (descriptors[0].revents & POLLIN) {
            cppcrosshair::ipc::serveOne(
                server, 0, [&](const std::string& command) -> std::string {
                    if (command == "STATUS" || command == "PING") {
                        return std::string("OK running backend=wayland ") +
                               (visible ? "visible" : "hidden");
                    }

                    if (command == "SHOW" || command == "HIDE" || command == "TOGGLE") {
                        if (command == "SHOW") visible = true;
                        else if (command == "HIDE") visible = false;
                        else visible = !visible;

                        bool success = true;
                        for (auto& surface : surfaces) {
                            success = attachBuffer(surface) && success;
                        }
                        wl_display_flush(display);
                        if (!success) return "ERR failed to update Wayland surfaces";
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
        }
    }

    cppcrosshair::ipc::closeServer(Service::Overlay, server);
    for (auto& surface : surfaces) destroyOutputSurface(surface);
    for (auto& output : registry.outputs) wl_output_destroy(output->output);
    zwlr_layer_shell_v1_destroy(registry.layerShell);
    wl_shm_destroy(registry.shm);
    wl_compositor_destroy(registry.compositor);
    wl_registry_destroy(waylandRegistry);
    wl_display_disconnect(display);
    return 0;
}
