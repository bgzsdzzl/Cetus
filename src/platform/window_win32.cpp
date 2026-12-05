#include "window.h"
#include "core/cetus_internal.h"
#include <windows.h>
#include <deque>
#include <string>

namespace cetus {
namespace {

const wchar_t* kWindowClass = L"CetusWindowClass";
bool g_classRegistered = false;

class Win32Window final : public IWindow {
public:
    Win32Window(uint32_t width, uint32_t height, const char* title, uint32_t flags) {
        registerClass();

        frameless_ = (flags & CT_WINDOW_FRAMELESS) != 0;
        const bool fullscreen = (flags & CT_WINDOW_FULLSCREEN) != 0;
        int w = static_cast<int>(width);
        int h = static_cast<int>(height);
        int winW = w;
        int winH = h;
        const DWORD style = frameless_ ? WS_POPUP : WS_OVERLAPPEDWINDOW;
        const DWORD exStyle = frameless_ ? WS_EX_APPWINDOW : WS_EX_OVERLAPPEDWINDOW;
        if (!frameless_) {
            RECT rect{ 0, 0, w, h };
            AdjustWindowRectEx(&rect, style, FALSE, exStyle);
            winW = rect.right - rect.left;
            winH = rect.bottom - rect.top;
        }

        int len = MultiByteToWideChar(CP_UTF8, 0, title ? title : "Cetus", -1, nullptr, 0);
        std::wstring wide(len > 0 ? static_cast<size_t>(len) : 1, L'\0');
        if (len > 0) MultiByteToWideChar(CP_UTF8, 0, title ? title : "Cetus", -1, wide.data(), len);

        hwnd_ = CreateWindowExW(
            exStyle, kWindowClass, wide.c_str(),
            style,
            CW_USEDEFAULT, CW_USEDEFAULT, winW, winH,
            nullptr, nullptr, GetModuleHandleW(nullptr), this);

        if (!hwnd_) {
            setLastError("CreateWindowExW failed");
            return;
        }
        width_ = width;
        height_ = height;
        ShowWindow(hwnd_, SW_SHOW);
        UpdateWindow(hwnd_);
        if (fullscreen) setFullscreen(true);
    }

    ~Win32Window() override {
        if (hwnd_) DestroyWindow(hwnd_);
    }

    void* nativeHandle() const override { return hwnd_; }
    uint32_t width() const override { return width_; }
    uint32_t height() const override { return height_; }

    void setFrameless(bool frameless) override {
        if (frameless_ == frameless) return;
        const bool wasFullscreen = fullscreen_;
        if (wasFullscreen) setFullscreen(false);
        frameless_ = frameless;
        const DWORD style = frameless_ ? WS_POPUP : WS_OVERLAPPEDWINDOW;
        const DWORD exStyle = frameless_ ? WS_EX_APPWINDOW : WS_EX_OVERLAPPEDWINDOW;
        SetWindowLongPtrW(hwnd_, GWL_STYLE, style);
        SetWindowLongPtrW(hwnd_, GWL_EXSTYLE, exStyle);
        SetWindowPos(hwnd_, nullptr, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
        if (wasFullscreen) setFullscreen(true);
    }
    bool frameless() const override { return frameless_; }

    void setFullscreen(bool fullscreen) override {
        if (!hwnd_ || fullscreen_ == fullscreen) return;
        if (fullscreen) {
            GetWindowRect(hwnd_, &restoreRect_);
            restoreValid_ = true;
            MONITORINFO info{ sizeof(info) };
            HMONITOR monitor = MonitorFromWindow(hwnd_, MONITOR_DEFAULTTONEAREST);
            if (GetMonitorInfoW(monitor, &info)) {
                SetWindowPos(hwnd_, nullptr,
                             info.rcMonitor.left, info.rcMonitor.top,
                             info.rcMonitor.right - info.rcMonitor.left,
                             info.rcMonitor.bottom - info.rcMonitor.top,
                             SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
            }
        } else if (restoreValid_) {
            SetWindowPos(hwnd_, nullptr,
                         restoreRect_.left, restoreRect_.top,
                         restoreRect_.right - restoreRect_.left,
                         restoreRect_.bottom - restoreRect_.top,
                         SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
            restoreValid_ = false;
        }
        fullscreen_ = fullscreen;
    }
    bool fullscreen() const override { return fullscreen_; }

    void pollEvents() override {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    bool popEvent(WindowEvent& out) override {
        if (events_.empty()) return false;
        out = events_.front();
        events_.pop_front();
        return true;
    }

    bool shouldClose() const override { return shouldClose_; }

    static LRESULT CALLBACK wndProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
        if (msg == WM_NCCREATE) {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lparam);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
        }
        auto* self = reinterpret_cast<Win32Window*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (self) {
            switch (msg) {
            case WM_CLOSE:
                self->shouldClose_ = true;
                self->events_.push_back({ WindowEventType::Close, 0.f, 0.f, 0, 0, 0 });
                return 0;
            case WM_SIZE:
                self->width_ = LOWORD(lparam);
                self->height_ = HIWORD(lparam);
                self->events_.push_back({ WindowEventType::Resize, 0.f, 0.f, 0, 0,
                                          static_cast<uint32_t>(self->width_),
                                          static_cast<uint32_t>(self->height_) });
                return 0;
            case WM_MOUSEMOVE:
                self->events_.push_back(WindowEvent{ WindowEventType::MouseMove,
                    static_cast<float>(static_cast<short>(LOWORD(lparam))),
                    static_cast<float>(static_cast<short>(HIWORD(lparam))), 0, 0, 0 });
                return 0;
            case WM_LBUTTONDOWN:
                SetCapture(hwnd);
                self->events_.push_back(WindowEvent{ WindowEventType::MouseDown,
                    static_cast<float>(static_cast<short>(LOWORD(lparam))),
                    static_cast<float>(static_cast<short>(HIWORD(lparam))), 0, 0, 0 });
                return 0;
            case WM_LBUTTONUP:
                ReleaseCapture();
                self->events_.push_back(WindowEvent{ WindowEventType::MouseUp,
                    static_cast<float>(static_cast<short>(LOWORD(lparam))),
                    static_cast<float>(static_cast<short>(HIWORD(lparam))), 0, 0, 0 });
                return 0;
            case WM_MOUSEWHEEL:
                self->events_.push_back(WindowEvent{ WindowEventType::MouseWheel,
                    static_cast<float>(static_cast<short>(LOWORD(lparam))),
                    static_cast<float>(static_cast<short>(HIWORD(lparam))), 0,
                    GET_WHEEL_DELTA_WPARAM(wparam), 0, 0 });
                return 0;
            case WM_CHAR:
                self->events_.push_back(WindowEvent{ WindowEventType::TextInput,
                    0.f, 0.f, static_cast<uint32_t>(wparam), 0, 0, 0 });
                return 0;
            case WM_KEYDOWN:
                self->events_.push_back({ WindowEventType::KeyDown, 0.f, 0.f,
                    static_cast<uint32_t>(wparam), 0, 0 });
                return 0;
            case WM_KEYUP:
                self->events_.push_back({ WindowEventType::KeyUp, 0.f, 0.f,
                    static_cast<uint32_t>(wparam), 0, 0 });
                return 0;
            case WM_DESTROY:
                PostQuitMessage(0);
                return 0;
            default:
                break;
            }
        }
        return DefWindowProcW(hwnd, msg, wparam, lparam);
    }

private:
    static void registerClass() {
        if (g_classRegistered) return;
        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(wc);
        wc.style = CS_HREDRAW | CS_VREDRAW;
        wc.lpfnWndProc = &Win32Window::wndProc;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
        wc.hbrBackground = nullptr;
        wc.lpszClassName = kWindowClass;
        if (!RegisterClassExW(&wc)) {
            setLastError("RegisterClassExW failed");
        }
        g_classRegistered = true;
    }

    HWND hwnd_ = nullptr;
    uint32_t width_ = 0;
    uint32_t height_ = 0;
    bool shouldClose_ = false;
    bool frameless_ = false;
    bool fullscreen_ = false;
    bool restoreValid_ = false;
    RECT restoreRect_{};
    std::deque<WindowEvent> events_;
};

} // namespace

IWindow* createPlatformWindow(uint32_t width, uint32_t height, const char* title, uint32_t flags) {
    auto* w = new Win32Window(width, height, title, flags);
    if (!w->nativeHandle()) { delete w; return nullptr; }
    return w;
}

void destroyPlatformWindow(IWindow* window) { delete window; }

} // namespace cetus
