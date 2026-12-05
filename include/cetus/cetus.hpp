/* Cetus - convenience C++ RAII wrappers over the C ABI. Header-only. */
#ifndef CETUS_HPP_INCLUDED
#define CETUS_HPP_INCLUDED

#include "cetus/cetus.h"
#include <memory>
#include <stdexcept>
#include <string>

namespace ct {

inline void check(CtResult r, const char* what) {
    if (r != CT_OK) {
        throw std::runtime_error(std::string(what) + ": " + (ct_last_error() ? ct_last_error() : "unknown error"));
    }
}

class Window {
public:
    Window(uint32_t w, uint32_t h, const char* title, uint32_t flags = CT_WINDOW_DEFAULT) {
        CtWindowDesc d{ w, h, title };
        check(ct_window_create_with_flags(&d, flags, &handle_), "ct_window_create_with_flags");
    }
    ~Window() { if (handle_) ct_window_destroy(handle_); }
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;
    void poll() { ct_window_poll_events(handle_); }
    bool shouldClose() const { return ct_window_should_close(handle_) != 0; }
    void* native() const { return ct_window_native_handle(handle_); }
    uint32_t width() const { return ct_window_width(handle_); }
    uint32_t height() const { return ct_window_height(handle_); }
    void setFrameless(bool frameless) { ct_window_set_frameless(handle_, frameless ? 1 : 0); }
    bool frameless() const { return ct_window_frameless(handle_) != 0; }
    void setFullscreen(bool fullscreen) { ct_window_set_fullscreen(handle_, fullscreen ? 1 : 0); }
    bool fullscreen() const { return ct_window_fullscreen(handle_) != 0; }
    CtWindow handle() const { return handle_; }
private:
    CtWindow handle_ = nullptr;
};

class Instance {
public:
    explicit Instance(CtBackend b = CT_BACKEND_AUTO) {
        check(ct_instance_create(b, &handle_), "ct_instance_create");
    }
    ~Instance() { if (handle_) ct_instance_destroy(handle_); }
    Instance(const Instance&) = delete;
    Instance& operator=(const Instance&) = delete;
    CtBackend backend() const { return ct_instance_backend(handle_); }
    const char* backendName() const { return ct_instance_backend_name(handle_); }
    CtInstance handle() const { return handle_; }
private:
    CtInstance handle_ = nullptr;
};

class Device {
public:
    explicit Device(Instance& instance) {
        check(ct_device_create(instance.handle(), &handle_), "ct_device_create");
    }
    ~Device() { if (handle_) ct_device_destroy(handle_); }
    Device(const Device&) = delete;
    Device& operator=(const Device&) = delete;
    CtDevice handle() const { return handle_; }
private:
    CtDevice handle_ = nullptr;
};

class Shader {
public:
    Shader(Device& dev, const void* vs, size_t vsLen, const void* fs, size_t fsLen, CtShaderFormat fmt) {
        check(ct_shader_create(dev.handle(), vs, vsLen, fs, fsLen, fmt, &handle_), "ct_shader_create");
    }
    ~Shader() { if (handle_) ct_shader_destroy(handle_); }
    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;
    CtShader handle() const { return handle_; }
private:
    CtShader handle_ = nullptr;
};

class Pipeline;

class Swapchain {
public:
    Swapchain(Device& dev, Window& win) {
        check(ct_swapchain_create(dev.handle(), win.handle(), &handle_), "ct_swapchain_create");
    }
    ~Swapchain() { if (handle_) ct_swapchain_destroy(handle_); }
    Swapchain(const Swapchain&) = delete;
    Swapchain& operator=(const Swapchain&) = delete;
    CtSwapchain handle() const { return handle_; }
    void size(uint32_t& w, uint32_t& h) const { ct_swapchain_get_size(handle_, &w, &h); }
    void begin() { check(ct_begin_frame(handle_), "ct_begin_frame"); }
    void pass(float r, float g, float b, float a) { check(ct_begin_render_pass(handle_, r, g, b, a), "ct_begin_render_pass"); }
    void endPass() { ct_end_render_pass(handle_); }
    void draw(uint32_t vertices, uint32_t instances = 1) { ct_draw(handle_, vertices, instances); }
    void present(bool vsync = true) { check(ct_end_frame(handle_, vsync ? 1 : 0), "ct_end_frame"); }
private:
    CtSwapchain handle_ = nullptr;
};

inline void bindPipeline(const Swapchain& sw, const Pipeline& p);

class Pipeline {
public:
    Pipeline(Device& dev, Swapchain& sw, Shader& sh) {
        check(ct_pipeline_create(dev.handle(), sw.handle(), sh.handle(), &handle_), "ct_pipeline_create");
    }
    ~Pipeline() { if (handle_) ct_pipeline_destroy(handle_); }
    Pipeline(const Pipeline&) = delete;
    Pipeline& operator=(const Pipeline&) = delete;
    CtPipeline handle() const { return handle_; }
private:
    CtPipeline handle_ = nullptr;
};

inline void bindPipeline(const Swapchain& sw, const Pipeline& p) {
    ct_bind_pipeline(sw.handle(), p.handle());
}

} /* namespace ct */

#endif /* CETUS_HPP_INCLUDED */
