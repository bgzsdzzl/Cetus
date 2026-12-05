#include "gl_loader.h"

namespace cetus::gl {

bool loadFunctions(Functions& out, GetProcAddressFn proc) {
    if (!proc) return false;
#define CETUS_GL_LOAD(name, ret, ...) out.name = reinterpret_cast<PFN_##name>(proc(#name));
    CETUS_GL_FUNCTIONS(CETUS_GL_LOAD)
#undef CETUS_GL_LOAD
    return out.glCreateShader && out.glCreateProgram && out.glDrawArrays &&
           out.glGenFramebuffers && out.glTexImage2D && out.glBindBuffer;
}

} // namespace cetus::gl
