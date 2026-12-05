#pragma once

#include "cetus/cetus.h"
#include "rhi/rhi.h"
#include "window_event.h"

namespace cetus {

class IWindow : public IWindowRHI {
public:
    virtual ~IWindow() = default;
    virtual void* nativeHandle() const override = 0;
    virtual uint32_t width() const override = 0;
    virtual uint32_t height() const override = 0;
    virtual void pollEvents() = 0;
    virtual bool popEvent(WindowEvent& out) = 0;
    virtual bool shouldClose() const = 0;
    virtual void setFrameless(bool frameless) = 0;
    virtual bool frameless() const = 0;
    virtual void setFullscreen(bool fullscreen) = 0;
    virtual bool fullscreen() const = 0;
};

IWindow* createPlatformWindow(uint32_t width, uint32_t height, const char* title, uint32_t flags);
void destroyPlatformWindow(IWindow* window);

IWindow* createX11Window(uint32_t width, uint32_t height, const char* title, uint32_t flags);
void destroyX11Window(IWindow* window);
IWindow* createWaylandWindow(uint32_t width, uint32_t height, const char* title, uint32_t flags);
void destroyWaylandWindow(IWindow* window);

} // namespace cetus
