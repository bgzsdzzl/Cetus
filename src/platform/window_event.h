#pragma once

#include <cstdint>

namespace cetus {

enum class WindowEventType {
    MouseMove,
    MouseDown,
    MouseUp,
    MouseWheel,
    KeyDown,
    KeyUp,
    TextInput,
    Resize,
    Close
};

struct WindowEvent {
    WindowEventType type = WindowEventType::Close;
    float x = 0.0f;
    float y = 0.0f;
    uint32_t key = 0;
    int32_t delta = 0;
    uint32_t width = 0;
    uint32_t height = 0;
};

enum class NativeHandleType { Win32 = 0, X11 = 1, Wayland = 2, Cocoa = 3 };
struct NativeHandleHeader {
    NativeHandleType type;
};

/* X11 needs both Display* and Window to create a Vulkan surface. */
struct X11NativeHandle {
    NativeHandleType type = NativeHandleType::X11;
    void* display = nullptr;
    unsigned long window = 0;
};

/* Wayland needs wl_display* and wl_surface*; tag lets the RHI pick the right surface extension. */
struct WaylandNativeHandle {
    NativeHandleType type = NativeHandleType::Wayland;
    void* display = nullptr;
    void* surface = nullptr;
};

} // namespace cetus
