#include "window.h"
#include "core/cetus_internal.h"
#include <wayland-client.h>
#include "xdg-shell-client-protocol.h"
#include "xdg-decoration-unstable-v1-client-protocol.h"
#include <algorithm>
#include <cstring>
#include <deque>
#include <string>

namespace cetus {
namespace {

class WaylandWindow final : public IWindow {
public:
    WaylandWindow(uint32_t width, uint32_t height, const char* title, uint32_t flags) {
        width_ = width;
        height_ = height;
        frameless_ = (flags & CT_WINDOW_FRAMELESS) != 0;
        fullscreen_ = false;
        display_ = wl_display_connect(nullptr);
        if (!display_) { setLastError("wl_display_connect failed"); return; }

        registry_ = wl_display_get_registry(display_);
        wl_registry_add_listener(registry_, &registryListener_, this);
        wl_display_roundtrip(display_);
        wl_display_roundtrip(display_);
        if (!compositor_ || !xdgBase_) {
            setLastError("Wayland compositor lacks wl_compositor/xdg_wm_base");
            logMessage(CT_LOG_ERROR, (std::string("Wayland: compositor=") +
                (compositor_ ? "yes" : "no") + " xdg_wm_base=" + (xdgBase_ ? "yes" : "no")).c_str());
            return;
        }

        surface_ = wl_compositor_create_surface(compositor_);
        xdgSurface_ = xdg_wm_base_get_xdg_surface(xdgBase_, surface_);
        xdgSurfaceListener_.configure = xdgSurfaceConfigure;
        xdg_surface_add_listener(xdgSurface_, &xdgSurfaceListener_, this);
        xdgToplevel_ = xdg_surface_get_toplevel(xdgSurface_);
        xdgToplevelListener_.configure = xdgToplevelConfigure;
        xdgToplevelListener_.close = xdgToplevelClose;
        xdg_toplevel_add_listener(xdgToplevel_, &xdgToplevelListener_, this);
        xdg_toplevel_set_title(xdgToplevel_, title ? title : "Cetus");
        xdg_wm_base_add_listener(xdgBase_, &xdgBaseListener_, this);
        if (decorationManager_) {
            decoration_ = zxdg_decoration_manager_v1_get_toplevel_decoration(decorationManager_, xdgToplevel_);
            applyFrameless();
        }
        wl_surface_commit(surface_);
        if (flags & CT_WINDOW_FULLSCREEN) setFullscreen(true);

        handle_.display = display_;
        handle_.surface = surface_;
        ready_ = true;
    }

    ~WaylandWindow() override {
        if (decoration_) zxdg_toplevel_decoration_v1_destroy(decoration_);
        if (decorationManager_) zxdg_decoration_manager_v1_destroy(decorationManager_);
        if (keyboard_) wl_keyboard_destroy(keyboard_);
        if (pointer_) wl_pointer_destroy(pointer_);
        if (seat_) wl_seat_destroy(seat_);
        if (xdgToplevel_) xdg_toplevel_destroy(xdgToplevel_);
        if (xdgSurface_) xdg_surface_destroy(xdgSurface_);
        if (surface_) wl_surface_destroy(surface_);
        if (xdgBase_) xdg_wm_base_destroy(xdgBase_);
        if (compositor_) wl_compositor_destroy(compositor_);
        if (registry_) wl_registry_destroy(registry_);
        if (display_) wl_display_disconnect(display_);
    }

    void* nativeHandle() const override {
        return ready_ ? const_cast<void*>(static_cast<const void*>(&handle_)) : nullptr;
    }
    uint32_t width() const override { return width_; }
    uint32_t height() const override { return height_; }

    void pollEvents() override {
        if (!display_) return;
        while (wl_display_prepare_read(display_) != 0) {
            wl_display_dispatch_pending(display_);
        }
        wl_display_flush(display_);
        wl_display_read_events(display_);
        wl_display_dispatch_pending(display_);
    }

    bool popEvent(WindowEvent& out) override {
        if (events_.empty()) return false;
        out = events_.front();
        events_.pop_front();
        return true;
    }

    bool shouldClose() const override { return closed_; }

    void setFrameless(bool frameless) override { frameless_ = frameless; applyFrameless(); }
    bool frameless() const override { return frameless_; }
    void applyFrameless() {
        if (!decoration_) return;
        zxdg_toplevel_decoration_v1_set_mode(decoration_,
            frameless_ ? ZXDG_TOPLEVEL_DECORATION_V1_MODE_CLIENT_SIDE
                       : ZXDG_TOPLEVEL_DECORATION_V1_MODE_SERVER_SIDE);
        if (display_) wl_display_flush(display_);
    }
    void setFullscreen(bool fullscreen) override {
        if (!xdgToplevel_ || fullscreen_ == fullscreen) return;
        if (fullscreen) xdg_toplevel_set_fullscreen(xdgToplevel_, nullptr);
        else xdg_toplevel_unset_fullscreen(xdgToplevel_);
        if (display_) wl_display_flush(display_);
        fullscreen_ = fullscreen;
    }
    bool fullscreen() const override { return fullscreen_; }

    void pushMouse(WindowEventType type, float x, float y) {
        events_.push_back(WindowEvent{ type, x, y, 0, 0, 0, 0 });
    }

private:
    static void registryGlobal(void* data, wl_registry* registry, uint32_t name,
                               const char* interface, uint32_t version) {
        auto* self = static_cast<WaylandWindow*>(data);
        if (std::strcmp(interface, "wl_compositor") == 0) {
            self->compositor_ = static_cast<wl_compositor*>(
                wl_registry_bind(registry, name, &wl_compositor_interface,
                                 std::min(version, 4u)));
        } else if (std::strcmp(interface, "xdg_wm_base") == 0) {
            self->xdgBase_ = static_cast<xdg_wm_base*>(
                wl_registry_bind(registry, name, &xdg_wm_base_interface,
                                 std::min(version, 1u)));
        } else if (std::strcmp(interface, zxdg_decoration_manager_v1_interface.name) == 0) {
            self->decorationManager_ = static_cast<zxdg_decoration_manager_v1*>(
                wl_registry_bind(registry, name, &zxdg_decoration_manager_v1_interface,
                                 std::min(version, 1u)));
        } else if (std::strcmp(interface, "wl_seat") == 0) {
            self->seat_ = static_cast<wl_seat*>(
                wl_registry_bind(registry, name, &wl_seat_interface,
                                 std::min(version, 4u)));
            wl_seat_add_listener(self->seat_, &self->seatListener_, self);
        }
        (void)version;
    }

    static void registryRemove(void*, wl_registry*, uint32_t) {}

    static void seatName(void*, wl_seat*, const char*) {}
    static void seatCapabilities(void* data, wl_seat* seat, uint32_t capabilities) {
        auto* self = static_cast<WaylandWindow*>(data);
        if ((capabilities & WL_SEAT_CAPABILITY_POINTER) && !self->pointer_) {
            self->pointer_ = wl_seat_get_pointer(seat);
            wl_pointer_add_listener(self->pointer_, &self->pointerListener_, self);
        }
        if ((capabilities & WL_SEAT_CAPABILITY_KEYBOARD) && !self->keyboard_) {
            self->keyboard_ = wl_seat_get_keyboard(seat);
            wl_keyboard_add_listener(self->keyboard_, &self->keyboardListener_, self);
        }
    }

    static void pointerEnter(void*, wl_pointer*, uint32_t, wl_surface*, wl_fixed_t, wl_fixed_t) {}
    static void pointerLeave(void*, wl_pointer*, uint32_t, wl_surface*) {}
    static void pointerMotion(void* data, wl_pointer*, uint32_t, wl_fixed_t x, wl_fixed_t y) {
        auto* self = static_cast<WaylandWindow*>(data);
        self->lastX_ = static_cast<float>(wl_fixed_to_double(x));
        self->lastY_ = static_cast<float>(wl_fixed_to_double(y));
        self->pushMouse(WindowEventType::MouseMove, self->lastX_, self->lastY_);
    }
    static void pointerButton(void* data, wl_pointer*, uint32_t, uint32_t,
                              uint32_t button, uint32_t state) {
        auto* self = static_cast<WaylandWindow*>(data);
        self->pushMouse(state == WL_POINTER_BUTTON_STATE_PRESSED
                        ? WindowEventType::MouseDown : WindowEventType::MouseUp,
                        self->lastX_, self->lastY_);
        (void)button;
    }
    static void pointerAxis(void* data, wl_pointer*, uint32_t, uint32_t axis,
                            wl_fixed_t value) {
        auto* self = static_cast<WaylandWindow*>(data);
        const int delta = static_cast<int>(wl_fixed_to_double(value) * 120.0);
        self->events_.push_back(WindowEvent{ WindowEventType::MouseWheel,
            self->lastX_, self->lastY_, 0, delta, 0, 0 });
        (void)axis;
    }

    static void keyboardKeymap(void*, wl_keyboard*, uint32_t, int, uint32_t) {}
    static void keyboardEnter(void*, wl_keyboard*, uint32_t, wl_surface*, wl_array*) {}
    static void keyboardLeave(void*, wl_keyboard*, uint32_t, wl_surface*) {}
    static void keyboardKey(void* data, wl_keyboard*, uint32_t, uint32_t, uint32_t key,
                            uint32_t state) {
        auto* self = static_cast<WaylandWindow*>(data);
        self->events_.push_back(WindowEvent{
            state == WL_KEYBOARD_KEY_STATE_PRESSED
                ? WindowEventType::KeyDown : WindowEventType::KeyUp,
            0.f, 0.f, key, 0, 0, 0 });
    }
    static void keyboardModifiers(void*, wl_keyboard*, uint32_t, uint32_t,
                                  uint32_t, uint32_t, uint32_t) {}

    static void xdgBasePing(void* data, xdg_wm_base* base, uint32_t serial) {
        (void)data;
        xdg_wm_base_pong(base, serial);
    }
    static void xdgSurfaceConfigure(void* data, xdg_surface* surface, uint32_t serial) {
        (void)data;
        xdg_surface_ack_configure(surface, serial);
    }
    static void xdgToplevelConfigure(void* data, xdg_toplevel*, int32_t width,
                                     int32_t height, wl_array* states) {
        auto* self = static_cast<WaylandWindow*>(data);
        self->fullscreen_ = false;
        const auto* stateData = static_cast<const uint32_t*>(states->data);
        const size_t stateCount = states->size / sizeof(uint32_t);
        for (size_t i = 0; i < stateCount; ++i) {
            if (stateData[i] == XDG_TOPLEVEL_STATE_FULLSCREEN) self->fullscreen_ = true;
        }
        if (width > 0) self->width_ = static_cast<uint32_t>(width);
        if (height > 0) self->height_ = static_cast<uint32_t>(height);
        self->events_.push_back(WindowEvent{ WindowEventType::Resize, 0.f, 0.f, 0, 0,
                                             self->width_, self->height_ });
    }
    static void xdgToplevelClose(void* data, xdg_toplevel*) {
        auto* self = static_cast<WaylandWindow*>(data);
        self->closed_ = true;
        self->events_.push_back(WindowEvent{ WindowEventType::Close, 0.f, 0.f, 0, 0, 0, 0 });
    }

    wl_registry_listener registryListener_{ registryGlobal, registryRemove };
    wl_seat_listener seatListener_{ seatCapabilities, seatName };
    wl_pointer_listener pointerListener_{
        pointerEnter, pointerLeave, pointerMotion, pointerButton, pointerAxis,
        nullptr, nullptr, nullptr, nullptr, nullptr
    };
    wl_keyboard_listener keyboardListener_{
        keyboardKeymap, keyboardEnter, keyboardLeave, keyboardKey, keyboardModifiers
    };
    xdg_wm_base_listener xdgBaseListener_{ xdgBasePing };
    xdg_surface_listener xdgSurfaceListener_{ xdgSurfaceConfigure };
    xdg_toplevel_listener xdgToplevelListener_{ xdgToplevelConfigure, xdgToplevelClose };

    wl_display* display_ = nullptr;
    wl_registry* registry_ = nullptr;
    wl_compositor* compositor_ = nullptr;
    xdg_wm_base* xdgBase_ = nullptr;
    zxdg_decoration_manager_v1* decorationManager_ = nullptr;
    zxdg_toplevel_decoration_v1* decoration_ = nullptr;
    wl_seat* seat_ = nullptr;
    wl_pointer* pointer_ = nullptr;
    wl_keyboard* keyboard_ = nullptr;
    wl_surface* surface_ = nullptr;
    xdg_surface* xdgSurface_ = nullptr;
    xdg_toplevel* xdgToplevel_ = nullptr;
    WaylandNativeHandle handle_;
    float lastX_ = 0.0f, lastY_ = 0.0f;
    uint32_t width_ = 0, height_ = 0;
    bool closed_ = false;
    bool ready_ = false;
    bool frameless_ = false;
    bool fullscreen_ = false;
    std::deque<WindowEvent> events_;
};

} // namespace

IWindow* createWaylandWindow(uint32_t width, uint32_t height, const char* title, uint32_t flags) {
    auto* window = new WaylandWindow(width, height, title, flags);
    if (!window->nativeHandle()) { delete window; return nullptr; }
    return window;
}

void destroyWaylandWindow(IWindow* window) { delete window; }

} // namespace cetus
