#include "gl_context.h"
#include "core/cetus_internal.h"
#include "platform/window_event.h"
#include <cstdio>
#include <cstring>

#if !defined(_WIN32) && !defined(__APPLE__)
#include <EGL/egl.h>
#include <GL/glx.h>
#endif

namespace cetus::gl {

#if defined(_WIN32)

#include <windows.h>

namespace {
constexpr int WGL_CONTEXT_MAJOR_VERSION_ARB = 0x2091;
constexpr int WGL_CONTEXT_MINOR_VERSION_ARB = 0x2092;
constexpr int WGL_CONTEXT_FLAGS_ARB = 0x2094;
constexpr int WGL_CONTEXT_PROFILE_MASK_ARB = 0x9126;
constexpr int WGL_CONTEXT_CORE_PROFILE_BIT_ARB = 0x00000001;

using PFNWGLGETPROCADDRESS = PROC (WINAPI*)(LPCSTR);
using PFNWGLMAKECURRENT = BOOL (WINAPI*)(HDC, HGLRC);
using PFNWGLCREATECONTEXT = HGLRC (WINAPI*)(HDC);
using PFNWGLDELETECONTEXT = BOOL (WINAPI*)(HGLRC);
using PFNWGCCREATECONTEXTATTRIBS = HGLRC (WINAPI*)(HDC, HGLRC, const int*);
} // namespace

struct GLContext::Impl {
    HWND hwnd = nullptr;
    HDC hdc = nullptr;
    HGLRC context = nullptr;
    PFNWGLMAKECURRENT makeCurrent = nullptr;
    PFNWGLDELETECONTEXT deleteContext = nullptr;
};

GLContext* GLContext::create(IWindowRHI* window, uint32_t requestedVersion) {
    if (!window || !window->nativeHandle()) return nullptr;
    auto* self = new GLContext();
    self->impl_ = new Impl();
    HWND hwnd = static_cast<HWND>(window->nativeHandle());
    HDC hdc = GetDC(hwnd);
    if (!hdc) { setLastError("WGL: GetDC failed"); delete self; return nullptr; }

    PIXELFORMATDESCRIPTOR pfd{};
    pfd.nSize = sizeof(pfd);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;
    pfd.cDepthBits = 24;
    pfd.cStencilBits = 8;
    pfd.iLayerType = PFD_MAIN_PLANE;
    int pixelFormat = ChoosePixelFormat(hdc, &pfd);
    if (!pixelFormat || !SetPixelFormat(hdc, pixelFormat, &pfd)) {
        setLastError("WGL: pixel format failed");
        ReleaseDC(hwnd, hdc);
        delete self; return nullptr;
    }

    HGLRC dummy = wglCreateContext(hdc);
    if (!dummy || !wglMakeCurrent(hdc, dummy)) {
        setLastError("WGL: dummy context failed");
        if (dummy) wglDeleteContext(dummy);
        ReleaseDC(hwnd, hdc);
        delete self; return nullptr;
    }
    auto proc = reinterpret_cast<PFNWGLGETPROCADDRESS>(wglGetProcAddress("wglGetProcAddress"));
    if (!proc) proc = wglGetProcAddress;
    auto createAttribs = reinterpret_cast<PFNWGCCREATECONTEXTATTRIBS>(proc("wglCreateContextAttribsARB"));
    HGLRC context = nullptr;
    int major = 0;
    int minor = 0;
    if (createAttribs) {
        auto attempt = [&](int ma, int mi) -> HGLRC {
            const int attribs[] = {
                WGL_CONTEXT_MAJOR_VERSION_ARB, ma,
                WGL_CONTEXT_MINOR_VERSION_ARB, mi,
                WGL_CONTEXT_PROFILE_MASK_ARB, WGL_CONTEXT_CORE_PROFILE_BIT_ARB,
                WGL_CONTEXT_FLAGS_ARB, 0,
                0, 0,
            };
            HGLRC created = createAttribs(hdc, nullptr, attribs);
            if (created) { major = ma; minor = mi; }
            return created;
        };
        if (requestedVersion == CT_OPENGL_AUTO || requestedVersion == CT_OPENGL_46) context = attempt(4, 6);
        if (!context) context = attempt(3, 3);
    }
    if (!context) {
        context = wglCreateContext(hdc);
        major = 2;
        minor = 1;
    }
    wglMakeCurrent(nullptr, nullptr);
    if (dummy) wglDeleteContext(dummy);
    if (!context || !wglMakeCurrent(hdc, context)) {
        setLastError("WGL: context creation failed");
        if (context) wglDeleteContext(context);
        ReleaseDC(hwnd, hdc);
        delete self; return nullptr;
    }

    HMODULE opengl = GetModuleHandleA("opengl32.dll");
    auto load = [proc, opengl](const char* name) -> void* {
        void* p = proc ? reinterpret_cast<void*>(proc(name)) : nullptr;
        if (!p && opengl) p = reinterpret_cast<void*>(GetProcAddress(opengl, name));
        return p;
    };
    if (!loadFunctions(self->functions_, load)) {
        setLastError("WGL: required OpenGL functions unavailable");
        wglMakeCurrent(nullptr, nullptr);
        wglDeleteContext(context);
        ReleaseDC(hwnd, hdc);
        delete self; return nullptr;
    }

    self->impl_->hwnd = hwnd;
    self->impl_->hdc = hdc;
    self->impl_->context = context;
    self->impl_->makeCurrent = wglMakeCurrent;
    self->impl_->deleteContext = wglDeleteContext;
    self->major_ = major;
    self->minor_ = minor;
    self->valid_ = true;
    return self;
}

void GLContext::swapBuffers() {
    if (impl_ && impl_->hdc) SwapBuffers(impl_->hdc);
}

GLContext::~GLContext() {
    if (!impl_) return;
    if (impl_->context) {
        if (impl_->makeCurrent) impl_->makeCurrent(nullptr, nullptr);
        if (impl_->deleteContext) impl_->deleteContext(impl_->context);
    }
    if (impl_->hdc && impl_->hwnd) ReleaseDC(impl_->hwnd, impl_->hdc);
    delete impl_;
}

#elif defined(__APPLE__)

struct GLContext::Impl {};
GLContext* GLContext::create(IWindowRHI*, uint32_t) {
    setLastError("OpenGL backend is not available on macOS");
    return nullptr;
}
void GLContext::swapBuffers() {}
GLContext::~GLContext() = default;

#else

namespace {
using PFNEGLGETPLATFORMDISPLAY = EGLDisplay (*)(EGLenum, void*, const EGLint*);
constexpr EGLenum EGL_PLATFORM_SURFACELESS_MESA = 0x31DD;
constexpr EGLint EGL_CONTEXT_MAJOR_VERSION_KHR = 0x3098;
constexpr EGLint EGL_CONTEXT_MINOR_VERSION_KHR = 0x309B;
constexpr EGLint EGL_CONTEXT_OPENGL_PROFILE_MASK_KHR = 0x3042;
constexpr EGLint EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT_KHR = 0x00000001;
constexpr EGLint EGL_OPENGL_API_KHR = 0x30A2;
} // namespace

struct GLContext::Impl {
    EGLDisplay display = EGL_NO_DISPLAY;
    EGLConfig config = nullptr;
    EGLContext context = EGL_NO_CONTEXT;
    EGLSurface surface = EGL_NO_SURFACE;
    Display* xDisplay = nullptr;
    Window xWindow = 0;
    GLXContext glxContext = nullptr;
};

GLContext* GLContext::create(IWindowRHI* window, uint32_t requestedVersion) {
    if (!window || !window->nativeHandle()) return nullptr;
    auto* header = static_cast<NativeHandleHeader*>(window->nativeHandle());
    void* nativeDisplay = nullptr;
    void* nativeWindow = nullptr;
    if (header->type == NativeHandleType::X11) {
        auto* handle = reinterpret_cast<X11NativeHandle*>(header);
        nativeDisplay = handle->display;
        nativeWindow = reinterpret_cast<void*>(handle->window);
    } else if (header->type == NativeHandleType::Wayland) {
        auto* handle = reinterpret_cast<WaylandNativeHandle*>(header);
        nativeDisplay = handle->display;
        nativeWindow = handle->surface;
    } else {
        setLastError("EGL: unsupported native window");
        return nullptr;
    }

    auto* self = new GLContext();
    self->impl_ = new Impl();

    if (header->type == NativeHandleType::X11) {
        auto* dpy = static_cast<Display*>(nativeDisplay);
        auto windowId = static_cast<Window>(reinterpret_cast<uintptr_t>(nativeWindow));
        const int fbAttribs[] = {
            GLX_RENDER_TYPE, GLX_RGBA_BIT,
            GLX_DRAWABLE_TYPE, GLX_WINDOW_BIT,
            GLX_RED_SIZE, 8,
            GLX_GREEN_SIZE, 8,
            GLX_BLUE_SIZE, 8,
            GLX_DEPTH_SIZE, 24,
            GLX_DOUBLEBUFFER, True,
            None,
        };
        int fbCount = 0;
        GLXFBConfig* configs = glXChooseFBConfig(dpy, DefaultScreen(dpy), fbAttribs, &fbCount);
        if (!configs || fbCount == 0) {
            setLastError("GLX: no suitable FBConfig");
            if (configs) XFree(configs);
            delete self; return nullptr;
        }
        XVisualInfo* visual = glXGetVisualFromFBConfig(dpy, configs[0]);
        if (!visual) {
            setLastError("GLX: no visual for FBConfig");
            XFree(configs);
            delete self; return nullptr;
        }
        using CreateAttribsFn = GLXContext (*)(Display*, GLXFBConfig, GLXContext, Bool, const int*);
        auto createAttribs = reinterpret_cast<CreateAttribsFn>(glXGetProcAddress(
            reinterpret_cast<const GLubyte*>("glXCreateContextAttribsARB")));
        GLXContext context = nullptr;
        int major = 0;
        int minor = 0;
        if (createAttribs) {
            auto attempt = [&](int ma, int mi) -> GLXContext {
                const int contextAttribs[] = {
                    0x2091, ma, 0x2092, mi, 0x9126, 0x00000001, None,
                };
                GLXContext created = createAttribs(dpy, configs[0], nullptr, True, contextAttribs);
                if (created) { major = ma; minor = mi; }
                return created;
            };
            if (requestedVersion == CT_OPENGL_AUTO || requestedVersion == CT_OPENGL_46) context = attempt(4, 6);
            if (!context) context = attempt(3, 3);
        }
        if (!context) {
            context = glXCreateContext(dpy, visual, nullptr, True);
            major = 2;
            minor = 1;
        }
        XFree(configs);
        XFree(visual);
        if (!context || !glXMakeCurrent(dpy, windowId, context)) {
            setLastError("GLX: cannot create or make context current");
            if (context) glXDestroyContext(dpy, context);
            delete self; return nullptr;
        }
        if (!loadFunctions(self->functions_, [](const char* name) -> void* {
                return reinterpret_cast<void*>(glXGetProcAddress(reinterpret_cast<const GLubyte*>(name)));
            })) {
            setLastError("GLX: required OpenGL functions unavailable");
            glXMakeCurrent(dpy, None, nullptr);
            glXDestroyContext(dpy, context);
            delete self; return nullptr;
        }
        self->impl_->xDisplay = dpy;
        self->impl_->xWindow = windowId;
        self->impl_->glxContext = context;
        self->major_ = major;
        self->minor_ = minor;
        self->valid_ = true;
        return self;
    }

    EGLDisplay display = eglGetDisplay(reinterpret_cast<EGLNativeDisplayType>(nativeDisplay));
    if (display == EGL_NO_DISPLAY || !eglInitialize(display, nullptr, nullptr)) {
        setLastError("EGL: initialize failed");
        delete self; return nullptr;
    }
    if (!eglBindAPI(EGL_OPENGL_API_KHR)) {
        setLastError("EGL: eglBindAPI failed");
        eglTerminate(display);
        delete self; return nullptr;
    }
    const EGLint configAttribs[] = {
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT,
        EGL_RED_SIZE, 8,
        EGL_GREEN_SIZE, 8,
        EGL_BLUE_SIZE, 8,
        EGL_DEPTH_SIZE, 24,
        EGL_NONE,
    };
    EGLConfig config = nullptr;
    EGLint configCount = 0;
    if (!eglChooseConfig(display, configAttribs, &config, 1, &configCount) || configCount == 0) {
        setLastError("EGL: no suitable config");
        eglTerminate(display);
        delete self; return nullptr;
    }
    int major = 0;
    int minor = 0;
    auto createWithVersion = [&](EGLDisplay d, EGLConfig c, int ma, int mi) -> EGLContext {
        const EGLint attrs[] = {
            EGL_CONTEXT_MAJOR_VERSION_KHR, ma,
            EGL_CONTEXT_MINOR_VERSION_KHR, mi,
            EGL_CONTEXT_OPENGL_PROFILE_MASK_KHR, EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT_KHR,
            EGL_NONE,
        };
        EGLContext created = eglCreateContext(d, c, EGL_NO_CONTEXT, attrs);
        if (created != EGL_NO_CONTEXT) { major = ma; minor = mi; }
        return created;
    };
    EGLContext context = EGL_NO_CONTEXT;
    if (requestedVersion == CT_OPENGL_AUTO || requestedVersion == CT_OPENGL_46) context = createWithVersion(display, config, 4, 6);
    if (context == EGL_NO_CONTEXT) context = createWithVersion(display, config, 3, 3);
    bool needFallback = context == EGL_NO_CONTEXT;
    EGLNativeWindowType windowHandle{};
    EGLSurface surface = EGL_NO_SURFACE;
    if (!needFallback) {
        std::memcpy(&windowHandle, &nativeWindow, sizeof(windowHandle) < sizeof(nativeWindow)
                                                  ? sizeof(windowHandle) : sizeof(nativeWindow));
        surface = eglCreateWindowSurface(display, config, windowHandle, nullptr);
        if (surface == EGL_NO_SURFACE || !eglMakeCurrent(display, surface, surface, context)) needFallback = true;
    }
    if (needFallback) {
        // Headless/CI fallback: surfaceless EGL with a 1x1 pbuffer. Presentation is a no-op.
        if (surface != EGL_NO_SURFACE) eglDestroySurface(display, surface);
        if (context != EGL_NO_CONTEXT) eglDestroyContext(display, context);
        eglTerminate(display);

        auto getPlatformDisplay = reinterpret_cast<PFNEGLGETPLATFORMDISPLAY>(
            eglGetProcAddress("eglGetPlatformDisplayEXT"));
        display = getPlatformDisplay
            ? getPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, nullptr)
            : EGL_NO_DISPLAY;
        if (display == EGL_NO_DISPLAY || !eglInitialize(display, nullptr, nullptr) ||
            !eglBindAPI(EGL_OPENGL_API_KHR)) {
            setLastError("EGL: no window surface and no surfaceless fallback");
            delete self; return nullptr;
        }
        const EGLint pbufferConfigAttribs[] = {
            EGL_SURFACE_TYPE, EGL_PBUFFER_BIT,
            EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT,
            EGL_RED_SIZE, 8,
            EGL_GREEN_SIZE, 8,
            EGL_BLUE_SIZE, 8,
            EGL_DEPTH_SIZE, 24,
            EGL_NONE,
        };
        if (!eglChooseConfig(display, pbufferConfigAttribs, &config, 1, &configCount) || configCount == 0) {
            char buf[160];
            std::snprintf(buf, sizeof(buf), "EGL: no pbuffer config (0x%x)", eglGetError());
            setLastError(buf);
            eglTerminate(display);
            delete self; return nullptr;
        }
        context = EGL_NO_CONTEXT;
        if (requestedVersion == CT_OPENGL_AUTO || requestedVersion == CT_OPENGL_46) context = createWithVersion(display, config, 4, 6);
        if (context == EGL_NO_CONTEXT) context = createWithVersion(display, config, 3, 3);
        const EGLint pbufferAttribs[] = { EGL_WIDTH, 1, EGL_HEIGHT, 1, EGL_NONE };
        surface = eglCreatePbufferSurface(display, config, pbufferAttribs);
        if (context == EGL_NO_CONTEXT || surface == EGL_NO_SURFACE ||
            !eglMakeCurrent(display, surface, surface, context)) {
            char buf[160];
            std::snprintf(buf, sizeof(buf), "EGL: surfaceless failed ctx=%d surf=%d err=0x%x",
                          context == EGL_NO_CONTEXT, surface == EGL_NO_SURFACE, eglGetError());
            setLastError(buf);
            if (surface != EGL_NO_SURFACE) eglDestroySurface(display, surface);
            if (context != EGL_NO_CONTEXT) eglDestroyContext(display, context);
            eglTerminate(display);
            delete self; return nullptr;
        }
    }
    if (!loadFunctions(self->functions_, [](const char* name) -> void* {
            return reinterpret_cast<void*>(eglGetProcAddress(name));
        })) {
        setLastError("EGL: required OpenGL functions unavailable");
        eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        eglDestroySurface(display, surface);
        eglDestroyContext(display, context);
        eglTerminate(display);
        delete self; return nullptr;
    }
    self->impl_->display = display;
    self->impl_->config = config;
    self->impl_->context = context;
    self->impl_->surface = surface;
    self->major_ = major;
    self->minor_ = minor;
    self->valid_ = true;
    return self;
}

void GLContext::swapBuffers() {
    if (!impl_) return;
    if (impl_->xDisplay && impl_->glxContext) glXSwapBuffers(impl_->xDisplay, impl_->xWindow);
    else if (impl_->display != EGL_NO_DISPLAY && impl_->surface != EGL_NO_SURFACE)
        eglSwapBuffers(impl_->display, impl_->surface);
}

GLContext::~GLContext() {
    if (!impl_) return;
    if (impl_->xDisplay && impl_->glxContext) {
        glXMakeCurrent(impl_->xDisplay, None, nullptr);
        glXDestroyContext(impl_->xDisplay, impl_->glxContext);
        return;
    }
    if (impl_->display != EGL_NO_DISPLAY) {
        eglMakeCurrent(impl_->display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        if (impl_->surface != EGL_NO_SURFACE) eglDestroySurface(impl_->display, impl_->surface);
        if (impl_->context != EGL_NO_CONTEXT) eglDestroyContext(impl_->display, impl_->context);
        eglTerminate(impl_->display);
    }
    delete impl_;
}

#endif

} // namespace cetus::gl
