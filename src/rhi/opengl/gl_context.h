#pragma once

#include "rhi/rhi.h"
#include "gl_loader.h"

namespace cetus::gl {

class GLContext {
public:
    static GLContext* create(IWindowRHI* window);
    ~GLContext();

    Functions& functions() { return functions_; }
    const Functions& functions() const { return functions_; }
    void swapBuffers();
    bool valid() const { return valid_; }

private:
    GLContext() = default;

    Functions functions_;
    bool valid_ = false;

#if defined(_WIN32)
    struct Impl;
    Impl* impl_ = nullptr;
#else
    struct Impl;
    Impl* impl_ = nullptr;
#endif
};

} // namespace cetus::gl
