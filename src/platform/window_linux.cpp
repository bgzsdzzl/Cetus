#include "window.h"
#include <cstdlib>

namespace cetus {

IWindow* createPlatformWindow(uint32_t width, uint32_t height, const char* title, uint32_t flags) {
    if (std::getenv("WAYLAND_DISPLAY")) {
        return createWaylandWindow(width, height, title, flags);
    }
    return createX11Window(width, height, title, flags);
}

void destroyPlatformWindow(IWindow* window) { delete window; }

} // namespace cetus
