#include "window.h"
#include <cstdlib>

namespace cetus {

IWindow* createPlatformWindow(uint32_t width, uint32_t height, const char* title) {
    if (std::getenv("WAYLAND_DISPLAY")) {
        return createWaylandWindow(width, height, title);
    }
    return createX11Window(width, height, title);
}

void destroyPlatformWindow(IWindow* window) { delete window; }

} // namespace cetus
