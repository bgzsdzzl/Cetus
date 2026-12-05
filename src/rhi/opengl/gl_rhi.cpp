#include "gl_rhi.h"
#include "core/cetus_internal.h"
#include <cetus/opengl_shader_paths.h>
#include <cstring>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

namespace cetus::gl {
namespace {

std::vector<char> readFile(const char* path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return {};
    return { std::istreambuf_iterator<char>(file), {} };
}

const char* builtinPath(const char* name, bool vertex) {
    if (std::strcmp(name, "triangle") == 0) return vertex ? CETUS_OGL_TRIANGLE_VERT_A : CETUS_OGL_TRIANGLE_FRAG_A;
    if (std::strcmp(name, "textured") == 0) return vertex ? CETUS_OGL_TEXTURED_VERT_A : CETUS_OGL_TEXTURED_FRAG_A;
    if (std::strcmp(name, "mesh3d") == 0) return vertex ? CETUS_OGL_MESH3D_VERT_A : CETUS_OGL_MESH3D_FRAG_A;
    if (std::strcmp(name, "post_gray") == 0) return vertex ? CETUS_OGL_POST_GRAY_VERT_A : CETUS_OGL_POST_GRAY_FRAG_A;
    if (std::strcmp(name, "post_invert") == 0) return vertex ? CETUS_OGL_POST_INVERT_VERT_A : CETUS_OGL_POST_INVERT_FRAG_A;
    if (std::strcmp(name, "post_sepia") == 0) return vertex ? CETUS_OGL_POST_SEPIA_VERT_A : CETUS_OGL_POST_SEPIA_FRAG_A;
    if (std::strcmp(name, "post_tonemap") == 0) return vertex ? CETUS_OGL_POST_TONEMAP_VERT_A : CETUS_OGL_POST_TONEMAP_FRAG_A;
    return nullptr;
}

GLuint compileShader(Functions& fn, GLenum type, const std::string& source, const char* label) {
    const GLchar* text = source.c_str();
    GLuint shader = fn.glCreateShader(type);
    if (!shader) return 0;
    fn.glShaderSource(shader, 1, &text, nullptr);
    fn.glCompileShader(shader);
    GLint ok = 0;
    fn.glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        GLint length = 0;
        fn.glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
        std::vector<char> log(length > 0 ? static_cast<size_t>(length) : 1, '\0');
        fn.glGetShaderInfoLog(shader, static_cast<GLsizei>(log.size()), nullptr, log.data());
        std::ostringstream msg;
        msg << "OpenGL shader compile failed (" << label << "): " << log.data();
        setLastError(msg.str());
        logMessage(CT_LOG_ERROR, msg.str().c_str());
        fn.glDeleteShader(shader);
        return 0;
    }
    return shader;
}

CtResult linkProgram(Functions& fn, GLPipeline* pipeline, const std::string& vs, const std::string& fs) {
    GLuint vertex = compileShader(fn, GL_VERTEX_SHADER, vs, "vertex");
    if (!vertex) return CT_ERR_SHADER;
    GLuint fragment = compileShader(fn, GL_FRAGMENT_SHADER, fs, "fragment");
    if (!fragment) { fn.glDeleteShader(vertex); return CT_ERR_SHADER; }
    pipeline->program = fn.glCreateProgram();
    if (!pipeline->program) {
        fn.glDeleteShader(vertex); fn.glDeleteShader(fragment);
        return CT_ERR_BACKEND;
    }
    fn.glAttachShader(pipeline->program, vertex);
    fn.glAttachShader(pipeline->program, fragment);
    fn.glLinkProgram(pipeline->program);
    GLint ok = 0;
    fn.glGetProgramiv(pipeline->program, GL_LINK_STATUS, &ok);
    if (!ok) {
        GLint length = 0;
        fn.glGetProgramiv(pipeline->program, GL_INFO_LOG_LENGTH, &length);
        std::vector<char> log(length > 0 ? static_cast<size_t>(length) : 1, '\0');
        fn.glGetProgramInfoLog(pipeline->program, static_cast<GLsizei>(log.size()), nullptr, log.data());
        std::ostringstream msg;
        msg << "OpenGL program link failed: " << log.data();
        setLastError(msg.str());
        logMessage(CT_LOG_ERROR, msg.str().c_str());
        fn.glDeleteProgram(pipeline->program);
        pipeline->program = 0;
        fn.glDeleteShader(vertex); fn.glDeleteShader(fragment);
        return CT_ERR_SHADER;
    }
    fn.glDeleteShader(vertex);
    fn.glDeleteShader(fragment);
    pipeline->textureUniform = fn.glGetUniformLocation(pipeline->program, "atlas");
    if (pipeline->textureUniform < 0) pipeline->textureUniform = fn.glGetUniformLocation(pipeline->program, "source");
    if (pipeline->textureUniform >= 0) {
        fn.glUseProgram(pipeline->program);
        fn.glUniform1i(pipeline->textureUniform, 0);
    }
    return CT_OK;
}

void setupAttributes(Functions& fn, size_t stride) {
    const bool is3D = stride == sizeof(CtVertex3D);
    fn.glEnableVertexAttribArray(0);
    fn.glVertexAttribPointer(0, is3D ? 3 : 2, GL_FLOAT, GL_FALSE,
                             static_cast<GLsizei>(stride), nullptr);
    fn.glEnableVertexAttribArray(1);
    fn.glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE,
                             static_cast<GLsizei>(stride),
                             reinterpret_cast<const GLvoid*>(static_cast<uintptr_t>(is3D ? 12 : 8)));
    fn.glEnableVertexAttribArray(2);
    fn.glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE,
                             static_cast<GLsizei>(stride),
                             reinterpret_cast<const GLvoid*>(static_cast<uintptr_t>(is3D ? 28 : 24)));
}

} // namespace

CtResult GLDevice::init() {
    return CT_OK;
}

uint32_t GLDevice::apiVersion() const {
    return context ? context->version() : 0;
}

GLDevice::~GLDevice() {
    delete context;
}

CtResult GLDevice::createSwapchain(IWindowRHI* window, ISwapchain** out) {
    if (!window || !out) return CT_ERR_INVALID_ARGUMENT;
    *out = nullptr;
    if (!context) {
        context = GLContext::create(window, requestedVersion);
        if (!context) return CT_ERR_BACKEND;
        fn = context->functions();
    }
    auto* sw = new GLSwapchain(this, window);
    CtResult r = sw->init();
    if (r != CT_OK) { delete sw; return r; }
    *out = sw;
    return CT_OK;
}

CtResult GLDevice::createShader(const void* vsCode, size_t vsSize,
                                const void* fsCode, size_t fsSize,
                                CtShaderFormat, IShader** out) {
    if (!vsCode || !fsCode || !out || vsSize == 0 || fsSize == 0) return CT_ERR_INVALID_ARGUMENT;
    *out = nullptr;
    auto* shader = new GLShader(this);
    shader->vertexSource.assign(static_cast<const char*>(vsCode), vsSize);
    shader->fragmentSource.assign(static_cast<const char*>(fsCode), fsSize);
    if (shader->vertexSource.find("#version") == std::string::npos ||
        shader->fragmentSource.find("#version") == std::string::npos) {
        setLastError("OpenGL backend requires GLSL source shaders");
        delete shader;
        return CT_ERR_SHADER;
    }
    *out = shader;
    return CT_OK;
}

CtResult GLDevice::createPipeline(ISwapchain* swapchain, IShader* shader, IPipeline** out) {
    (void)swapchain;
    if (!shader || !out) return CT_ERR_INVALID_ARGUMENT;
    *out = nullptr;
    auto* glShader = static_cast<GLShader*>(shader);
    auto* pipeline = new GLPipeline(this);
    CtResult r = linkProgram(fn, pipeline, glShader->vertexSource, glShader->fragmentSource);
    if (r != CT_OK) { delete pipeline; return r; }
    *out = pipeline;
    return CT_OK;
}

CtResult GLDevice::createPipelineForTarget(IRenderTarget* target, IShader* shader,
                                           bool, bool depthTest, IPipeline** out) {
    (void)target;
    CtResult r = createPipeline(nullptr, shader, out);
    if (r != CT_OK) return r;
    static_cast<GLPipeline*>(*out)->depthTest = depthTest;
    return CT_OK;
}

CtResult GLDevice::createTexture(uint32_t width, uint32_t height,
                                 const void* pixels, ITexture** out) {
    if (!out || width == 0 || height == 0) return CT_ERR_INVALID_ARGUMENT;
    *out = nullptr;
    auto* texture = new GLTexture(this);
    CtResult r = texture->init(width, height, pixels);
    if (r != CT_OK) { delete texture; return r; }
    *out = texture;
    return CT_OK;
}

CtResult GLDevice::createRenderTarget(ISwapchain* swapchain, uint32_t width, uint32_t height,
                                      bool depth, IRenderTarget** out) {
    (void)swapchain;
    if (!out || width == 0 || height == 0) return CT_ERR_INVALID_ARGUMENT;
    *out = nullptr;
    auto* target = new GLRenderTarget(this, width, height, depth);
    CtResult r = target->init();
    if (r != CT_OK) { delete target; return r; }
    *out = target;
    return CT_OK;
}

CtResult GLDevice::createBuffer(size_t size, const void* data, IBuffer** out) {
    if (!out || size == 0) return CT_ERR_INVALID_ARGUMENT;
    *out = nullptr;
    auto* buffer = new GLBuffer();
    buffer->data.resize(size);
    if (data) std::memcpy(buffer->data.data(), data, size);
    *out = buffer;
    return CT_OK;
}

void GLDevice::waitIdle() {
    if (fn.glFinish) fn.glFinish();
}

CtResult GLBuffer::update(size_t offset, const void* src, size_t size) {
    if (!src || offset + size > data.size()) return CT_ERR_INVALID_ARGUMENT;
    std::memcpy(data.data() + offset, src, size);
    return CT_OK;
}

GLPipeline::~GLPipeline() {
    if (dev && dev->fn.glDeleteProgram && program) dev->fn.glDeleteProgram(program);
}

GLTexture::~GLTexture() {
    if (dev && dev->fn.glDeleteTextures && texture) dev->fn.glDeleteTextures(1, &texture);
}

CtResult GLTexture::init(uint32_t width, uint32_t height, const void* pixels) {
    texWidth = width;
    texHeight = height;
    auto& fn = dev->fn;
    fn.glGenTextures(1, &texture);
    if (!texture) return CT_ERR_BACKEND;
    fn.glBindTexture(GL_TEXTURE_2D, texture);
    fn.glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    fn.glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, static_cast<GLsizei>(width), static_cast<GLsizei>(height),
                    0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    fn.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    fn.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    fn.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    fn.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    return CT_OK;
}

CtResult GLTexture::update(const void* pixels, uint32_t width, uint32_t height) {
    if (!pixels || width != texWidth || height != texHeight) return CT_ERR_INVALID_ARGUMENT;
    auto& fn = dev->fn;
    fn.glBindTexture(GL_TEXTURE_2D, texture);
    fn.glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    fn.glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, static_cast<GLsizei>(width), static_cast<GLsizei>(height),
                       GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    return CT_OK;
}

GLSwapchain::~GLSwapchain() {
    auto& fn = dev->fn;
    if (vertexBuffer) fn.glDeleteBuffers(1, &vertexBuffer);
    if (vertexArray) fn.glDeleteVertexArrays(1, &vertexArray);
}

CtResult GLSwapchain::init() {
    auto& fn = dev->fn;
    fn.glGenVertexArrays(1, &vertexArray);
    fn.glGenBuffers(1, &vertexBuffer);
    if (!vertexArray || !vertexBuffer) return CT_ERR_BACKEND;
    fn.glBindVertexArray(vertexArray);
    fn.glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer);
    return CT_OK;
}

CtResult GLSwapchain::beginFrame() {
    auto& fn = dev->fn;
    fn.glBindFramebuffer(GL_FRAMEBUFFER, 0);
    fn.glDisable(GL_SCISSOR_TEST);
    fn.glDisable(GL_DEPTH_TEST);
    fn.glDisable(GL_CULL_FACE);
    fn.glEnable(GL_BLEND);
    fn.glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    scissorEnabled = false;
    currentPipeline = nullptr;
    recording = true;
    return CT_OK;
}

CtResult GLSwapchain::beginPass(float r, float g, float b, float a) {
    auto& fn = dev->fn;
    uint32_t width = 0, height = 0;
    getSize(width, height);
    fn.glViewport(0, 0, static_cast<GLsizei>(width), static_cast<GLsizei>(height));
    fn.glClearColor(r, g, b, a);
    fn.glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    currentPipeline = nullptr;
    recording = true;
    return CT_OK;
}

void GLSwapchain::bindPipeline(IPipeline* pipeline) {
    currentPipeline = static_cast<GLPipeline*>(pipeline);
    if (!currentPipeline) return;
    dev->fn.glUseProgram(currentPipeline->program);
    if (currentPipeline->depthTest) dev->fn.glEnable(GL_DEPTH_TEST);
    else dev->fn.glDisable(GL_DEPTH_TEST);
}

void GLSwapchain::bindTexture(ITexture* texture) {
    if (!currentPipeline) return;
    auto* tex = dynamic_cast<GLTexture*>(texture);
    if (!tex) return;
    dev->fn.glActiveTexture(GL_TEXTURE0);
    dev->fn.glBindTexture(GL_TEXTURE_2D, tex->texture);
    if (currentPipeline->textureUniform >= 0) dev->fn.glUniform1i(currentPipeline->textureUniform, 0);
}

void GLSwapchain::setScissor(bool enable, float x, float y, float width, float height) {
    auto& fn = dev->fn;
    scissorEnabled = enable;
    if (!enable) { fn.glDisable(GL_SCISSOR_TEST); return; }
    fn.glEnable(GL_SCISSOR_TEST);
    fn.glScissor(static_cast<GLint>(x), static_cast<GLint>(y),
                 static_cast<GLsizei>(width), static_cast<GLsizei>(height));
}

void GLSwapchain::draw(uint32_t vertexCount, uint32_t instanceCount) {
    if (instanceCount > 0) dev->fn.glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertexCount));
}

CtResult GLSwapchain::drawVertices(const void* vertices, size_t dataSize, uint32_t vertexCount) {
    if (!vertices || vertexCount == 0 || dataSize == 0) return CT_OK;
    auto& fn = dev->fn;
    if (dataSize > vertexCapacity) {
        fn.glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer);
        fn.glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(dataSize), nullptr, GL_DYNAMIC_DRAW);
        vertexCapacity = dataSize;
    }
    fn.glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer);
    fn.glBufferSubData(GL_ARRAY_BUFFER, 0, static_cast<GLsizeiptr>(dataSize), vertices);
    setupAttributes(fn, dataSize / vertexCount);
    return CT_OK;
}

void GLSwapchain::endPass() {
    recording = false;
}

CtResult GLSwapchain::present(bool) {
    if (!dev->context || !dev->context->valid()) return CT_ERR_BACKEND;
    dev->context->swapBuffers();
    return CT_OK;
}

void GLSwapchain::getSize(uint32_t& width, uint32_t& height) const {
    width = window->width();
    height = window->height();
}

GLRenderTarget::~GLRenderTarget() {
    auto& fn = dev->fn;
    if (depthBuffer) fn.glDeleteRenderbuffers(1, &depthBuffer);
    if (framebuffer) fn.glDeleteFramebuffers(1, &framebuffer);
}

CtResult GLRenderTarget::init() {
    auto& fn = dev->fn;
    CtResult r = color.init(texWidth, texHeight, nullptr);
    if (r != CT_OK) return r;
    fn.glGenFramebuffers(1, &framebuffer);
    if (!framebuffer) return CT_ERR_BACKEND;
    fn.glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    fn.glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, color.texture, 0);
    if (hasDepth) {
        fn.glGenRenderbuffers(1, &depthBuffer);
        fn.glBindRenderbuffer(GL_RENDERBUFFER, depthBuffer);
        fn.glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24,
                                 static_cast<GLsizei>(texWidth), static_cast<GLsizei>(texHeight));
        fn.glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depthBuffer);
    }
    const GLenum status = fn.glCheckFramebufferStatus(GL_FRAMEBUFFER);
    fn.glBindFramebuffer(GL_FRAMEBUFFER, 0);
    if (status != GL_FRAMEBUFFER_COMPLETE) {
        setLastError("OpenGL render target incomplete");
        return CT_ERR_BACKEND;
    }
    return CT_OK;
}

CtResult GLRenderTarget::beginPass(float r, float g, float b, float a) {
    auto& fn = dev->fn;
    fn.glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    fn.glViewport(0, 0, static_cast<GLsizei>(texWidth), static_cast<GLsizei>(texHeight));
    fn.glClearColor(r, g, b, a);
    fn.glClearDepth(1.0f);
    fn.glDepthMask(GL_TRUE);
    fn.glClear(GL_COLOR_BUFFER_BIT | (hasDepth ? GL_DEPTH_BUFFER_BIT : 0));
    if (hasDepth) fn.glEnable(GL_DEPTH_TEST);
    currentPipeline = nullptr;
    recording = true;
    return CT_OK;
}

void GLRenderTarget::bindPipeline(IPipeline* pipeline) {
    currentPipeline = static_cast<GLPipeline*>(pipeline);
    if (!currentPipeline) return;
    dev->fn.glUseProgram(currentPipeline->program);
    if (currentPipeline->depthTest) dev->fn.glEnable(GL_DEPTH_TEST);
    else dev->fn.glDisable(GL_DEPTH_TEST);
}

void GLRenderTarget::bindTexture(ITexture* texture) {
    if (!currentPipeline) return;
    auto* tex = dynamic_cast<GLTexture*>(texture);
    if (!tex) return;
    dev->fn.glActiveTexture(GL_TEXTURE0);
    dev->fn.glBindTexture(GL_TEXTURE_2D, tex->texture);
    if (currentPipeline->textureUniform >= 0) dev->fn.glUniform1i(currentPipeline->textureUniform, 0);
}

void GLRenderTarget::draw(uint32_t vertexCount, uint32_t instanceCount) {
    if (instanceCount > 0) dev->fn.glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertexCount));
}

CtResult GLRenderTarget::drawVertices(const void* vertices, size_t dataSize, uint32_t vertexCount) {
    if (!vertices || vertexCount == 0 || dataSize == 0) return CT_OK;
    auto& fn = dev->fn;
    GLuint buffer = 0;
    fn.glGenBuffers(1, &buffer);
    fn.glBindBuffer(GL_ARRAY_BUFFER, buffer);
    fn.glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(dataSize), vertices, GL_STATIC_DRAW);
    setupAttributes(fn, dataSize / vertexCount);
    draw(vertexCount, 1);
    fn.glDeleteBuffers(1, &buffer);
    return CT_OK;
}

void GLRenderTarget::endPass() {
    dev->fn.glBindFramebuffer(GL_FRAMEBUFFER, 0);
    recording = false;
}

void GLRenderTarget::getSize(uint32_t& width, uint32_t& height) const {
    width = texWidth;
    height = texHeight;
}

CtResult GLRenderTarget::readPixels(void* pixels, size_t size) {
    if (!pixels || size < static_cast<size_t>(texWidth) * texHeight * 4) return CT_ERR_INVALID_ARGUMENT;
    auto& fn = dev->fn;
    fn.glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    fn.glPixelStorei(GL_PACK_ALIGNMENT, 1);
    fn.glReadPixels(0, 0, static_cast<GLsizei>(texWidth), static_cast<GLsizei>(texHeight),
                    GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    fn.glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return CT_OK;
}

CtResult createGLDevice(IDevice** out, uint32_t version) {
    if (!out) return CT_ERR_INVALID_ARGUMENT;
    *out = nullptr;
    auto* dev = new GLDevice();
    dev->requestedVersion = version ? version : CT_OPENGL_AUTO;
    CtResult r = dev->init();
    if (r != CT_OK) { delete dev; return r; }
    *out = dev;
    return CT_OK;
}

} // namespace cetus::gl
