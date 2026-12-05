#pragma once

#include "rhi/rhi.h"
#include "gl_loader.h"

namespace cetus::gl {

class GLContext {
public:
    static GLContext* create(IWindowRHI* window, uint32_t requestedVersion);
    ~GLContext();

    Functions& functions() { return functions_; }
    const Functions& functions() const { return functions_; }
    void swapBuffers();
    bool valid() const { return valid_; }
    uint32_t version() const { return static_cast<uint32_t>(major_ * 10 + minor_); }

private:
    GLContext() = default;

    Functions functions_;
    bool valid_ = false;
    int major_ = 0;
    int minor_ = 0;

#if defined(_WIN32)
    struct Impl;
    Impl* impl_ = nullptr;
#else
    struct Impl;
    Impl* impl_ = nullptr;
#endif
};

} // namespace cetus::gl
