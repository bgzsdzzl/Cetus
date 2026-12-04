#include "window.h"
#include "core/cetus_internal.h"
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <deque>

namespace cetus {
namespace {

class X11Window final : public IWindow {
public:
    X11Window(uint32_t width, uint32_t height, const char* title) {
        display_ = XOpenDisplay(nullptr);
        if (!display_) { setLastError("XOpenDisplay failed"); return; }
        int screen = DefaultScreen(display_);
        window_ = XCreateSimpleWindow(display_, RootWindow(display_, screen),
            0, 0, width, height, 0,
            BlackPixel(display_, screen), WhitePixel(display_, screen));
        XStoreName(display_, window_, title);
        XSelectInput(display_, window_,
            StructureNotifyMask | KeyPressMask | KeyReleaseMask |
            ButtonPressMask | ButtonReleaseMask | PointerMotionMask);
        XMapWindow(display_, window_);
        handle_.display = display_;
        handle_.window = window_;
        width_ = width;
        height_ = height;
        wmDelete_ = XInternAtom(display_, "WM_DELETE_WINDOW", False);
        XSetWMProtocols(display_, window_, &wmDelete_, 1);
    }

    ~X11Window() override {
        if (display_) {
            if (window_) XDestroyWindow(display_, window_);
            XCloseDisplay(display_);
        }
    }

    void* nativeHandle() const override { return const_cast<void*>(static_cast<const void*>(&handle_)); }
    uint32_t width() const override { return width_; }
    uint32_t height() const override { return height_; }

    void pollEvents() override {
        if (!display_) return;
        while (XPending(display_)) {
            XEvent e;
            XNextEvent(display_, &e);
            if (e.type == ClientMessage) {
                Atom a = static_cast<Atom>(e.xclient.data.l[0]);
                if (a == wmDelete_) {
                    shouldClose_ = true;
                    events_.push_back({ WindowEventType::Close, 0.f, 0.f, 0, 0, 0 });
                }
            } else if (e.type == ConfigureNotify) {
                width_ = static_cast<uint32_t>(e.xconfigure.width);
                height_ = static_cast<uint32_t>(e.xconfigure.height);
                events_.push_back({ WindowEventType::Resize, 0.f, 0.f, 0, 0,
                                    static_cast<uint32_t>(width_), static_cast<uint32_t>(height_) });
            } else if (e.type == MotionNotify) {
                events_.push_back({ WindowEventType::MouseMove,
                    static_cast<float>(e.xmotion.x), static_cast<float>(e.xmotion.y), 0, 0, 0 });
            } else if (e.type == ButtonPress) {
                events_.push_back({ WindowEventType::MouseDown,
                    static_cast<float>(e.xbutton.x), static_cast<float>(e.xbutton.y), 0, 0, 0 });
            } else if (e.type == ButtonRelease) {
                events_.push_back({ WindowEventType::MouseUp,
                    static_cast<float>(e.xbutton.x), static_cast<float>(e.xbutton.y), 0, 0, 0 });
            } else if (e.type == KeyPress) {
                events_.push_back({ WindowEventType::KeyDown, 0.f, 0.f,
                    static_cast<uint32_t>(e.xkey.keycode), 0, 0 });
            } else if (e.type == KeyRelease) {
                events_.push_back({ WindowEventType::KeyUp, 0.f, 0.f,
                    static_cast<uint32_t>(e.xkey.keycode), 0, 0 });
            }
        }
    }

    bool popEvent(WindowEvent& out) override {
        if (events_.empty()) return false;
        out = events_.front();
        events_.pop_front();
        return true;
    }

    bool shouldClose() const override { return shouldClose_; }

private:
    std::deque<WindowEvent> events_;
    X11NativeHandle handle_;
    Display* display_ = nullptr;
    Window window_ = 0;
    Atom wmDelete_ = 0;
    uint32_t width_ = 0;
    uint32_t height_ = 0;
    bool shouldClose_ = false;
};

} // namespace

IWindow* createX11Window(uint32_t width, uint32_t height, const char* title) {
    auto* w = new X11Window(width, height, title);
    if (!w->nativeHandle()) { delete w; return nullptr; }
    return w;
}

void destroyX11Window(IWindow* window) { delete window; }

} // namespace cetus
