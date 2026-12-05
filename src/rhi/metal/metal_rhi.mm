#include "rhi.h"
#include "core/cetus_internal.h"
#include <cstring>
#include <string>
#include <vector>

#ifdef __APPLE__

#include <spirv_cross.hpp>
#include <spirv_msl.hpp>

#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#import <AppKit/NSWindow.h>

namespace cetus::metal {

class MetalDevice;

class MetalBuffer final : public IBuffer {
public:
    explicit MetalBuffer(MetalDevice* dev) : dev(dev) {}
    ~MetalBuffer() override = default;
    CtResult init(size_t size, const void* data);
    CtResult update(size_t offset, const void* data, size_t size) override;
    size_t size() const override { return bufferSize; }

    MetalDevice* dev;
    id<MTLBuffer> buffer = nil;
    size_t bufferSize = 0;
};

class MetalTexture final : public ITexture {
public:
    explicit MetalTexture(MetalDevice* dev) : dev(dev) {}
    ~MetalTexture() override = default;
    CtResult init(uint32_t width, uint32_t height, const void* pixels);
    CtResult update(const void* pixels, uint32_t width, uint32_t height) override;
    uint32_t width() const override { return texWidth; }
    uint32_t height() const override { return texHeight; }

    MetalDevice* dev;
    id<MTLTexture> texture = nil;
    uint32_t texWidth = 0;
    uint32_t texHeight = 0;
};

class MetalShader final : public IShader {
public:
    explicit MetalShader(MetalDevice* dev) : dev(dev) {}
    ~MetalShader() override;
    MetalDevice* dev;
    id<MTLLibrary> vertexLibrary = nil;
    id<MTLLibrary> fragmentLibrary = nil;
    id<MTLFunction> vertex = nil;
    id<MTLFunction> fragment = nil;
};

class MetalPipeline final : public IPipeline {
public:
    explicit MetalPipeline(MetalDevice* dev) : dev(dev) {}
    ~MetalPipeline() override = default;
    MetalDevice* dev;
    id<MTLRenderPipelineState> state = nil;
};

class MetalSwapchain final : public ISwapchain {
public:
    MetalSwapchain(MetalDevice* dev, IWindowRHI* window) : dev(dev), window(window) {}
    ~MetalSwapchain() override;
    CtResult init();
    CtResult beginFrame() override;
    CtResult beginPass(float r, float g, float b, float a) override;
    void bindPipeline(IPipeline* pipeline) override;
    void bindTexture(ITexture* texture) override;
    void setScissor(bool enable, float x, float y, float w, float h) override;
    void draw(uint32_t vertexCount, uint32_t instanceCount) override;
    CtResult drawVertices(const void* vertices, size_t dataSize, uint32_t vertexCount) override;
    void endPass() override;
    CtResult present(bool vsync) override;
    void getSize(uint32_t& width, uint32_t& height) const override;

    MetalDevice* dev;
    IWindowRHI* window;
    CAMetalLayer* layer = nil;
    MTLRenderPassDescriptor* pass = nil;
    id<MTLCommandBuffer> commandBuffer = nil;
    id<MTLRenderCommandEncoder> encoder = nil;
    id<CAMetalDrawable> drawable = nil;
    MetalPipeline* currentPipeline = nullptr;
    id<MTLBuffer> frameVertexBuffer = nil;
    uint32_t width = 0;
    uint32_t height = 0;
};

class MetalDevice final : public IDevice {
public:
    ~MetalDevice() override = default;
    CtResult init();
    CtBackend backend() const override { return CT_BACKEND_METAL; }
    CtResult createSwapchain(IWindowRHI* window, ISwapchain** out) override;
    CtResult createShader(const void* vsCode, size_t vsSize,
                          const void* fsCode, size_t fsSize,
                          CtShaderFormat format, IShader** out) override;
    CtResult createPipeline(ISwapchain* swapchain, IShader* shader, IPipeline** out) override;
    CtResult createPipelineForTarget(IRenderTarget* target, IShader* shader,
                                     bool use3D, bool depthTest, IPipeline** out) override;
    CtResult createTexture(uint32_t width, uint32_t height, const void* pixels, ITexture** out) override;
    CtResult createRenderTarget(ISwapchain* swapchain, uint32_t width, uint32_t height, bool depth, IRenderTarget** out) override;
    CtResult createBuffer(size_t size, const void* data, IBuffer** out) override;
    void waitIdle() override {}

    id<MTLDevice> device = nil;
    id<MTLCommandQueue> queue = nil;
    id<MTLSamplerState> sampler = nil;
};

CtResult MetalDevice::init() {
    device = MTLCreateSystemDefaultDevice();
    if (!device) { setLastError("MTLCreateSystemDefaultDevice failed"); return CT_ERR_BACKEND; }
    queue = [device newCommandQueue];
    if (!queue) { setLastError("newCommandQueue failed"); return CT_ERR_BACKEND; }
    MTLSamplerDescriptor* samplerDesc = [[MTLSamplerDescriptor alloc] init];
    samplerDesc.minFilter = MTLSamplerMinMagFilterLinear;
    samplerDesc.magFilter = MTLSamplerMinMagFilterLinear;
    samplerDesc.sAddressMode = MTLSamplerAddressModeClampToEdge;
    samplerDesc.tAddressMode = MTLSamplerAddressModeClampToEdge;
    sampler = [device newSamplerStateWithDescriptor:samplerDesc];
    [samplerDesc release];
    logMessage(CT_LOG_INFO, (std::string("Metal device: ") + [[device name] UTF8String]).c_str());
    return CT_OK;
}

CtResult MetalDevice::createSwapchain(IWindowRHI* window, ISwapchain** out) {
    if (!window || !out) return CT_ERR_INVALID_ARGUMENT;
    auto* sw = new MetalSwapchain(this, window);
    CtResult r = sw->init();
    if (r != CT_OK) { delete sw; return r; }
    *out = sw;
    return CT_OK;
}

MetalShader::~MetalShader() {
    if (vertexLibrary) [vertexLibrary release];
    if (fragmentLibrary) [fragmentLibrary release];
}

namespace {
CtResult translateSpirvToMSL(const void* code, size_t size,
                             id<MTLDevice> device, const char* label,
                             id<MTLLibrary>& library, id<MTLFunction>& function) {
    if (!code || size % 4 != 0) {
        setLastError("invalid SPIR-V blob size");
        return CT_ERR_SHADER;
    }
    const auto* words = static_cast<const uint32_t*>(code);
    try {
        spirv_cross::CompilerMSL compiler(std::vector<uint32_t>(words, words + size / 4));
        const std::string source = compiler.compile();
        NSError* error = nil;
        library = [device newLibraryWithSource:[NSString stringWithUTF8String:source.c_str()]
                                       options:nil error:&error];
        if (!library) {
            setLastError(error ? [[error localizedDescription] UTF8String] : "newLibraryWithSource failed");
            return CT_ERR_SHADER;
        }
        function = [library newFunctionWithName:@"main"];
        if (!function) {
            std::string message = std::string(label) + ": MSL function 'main' not found";
            setLastError(message);
            return CT_ERR_SHADER;
        }
    } catch (const std::exception& e) {
        setLastError(e.what());
        return CT_ERR_SHADER;
    }
    return CT_OK;
}
} // namespace

CtResult MetalDevice::createShader(const void* vsCode, size_t vsSize,
                                   const void* fsCode, size_t fsSize,
                                   CtShaderFormat, IShader** out) {
    if (!vsCode || !fsCode || !out) return CT_ERR_INVALID_ARGUMENT;
    *out = nullptr;
    auto* shader = new MetalShader(this);
    CtResult r = translateSpirvToMSL(vsCode, vsSize, device, "vertex",
                                     shader->vertexLibrary, shader->vertex);
    if (r != CT_OK) { delete shader; return r; }
    r = translateSpirvToMSL(fsCode, fsSize, device, "fragment",
                            shader->fragmentLibrary, shader->fragment);
    if (r != CT_OK) { delete shader; return r; }
    *out = shader;
    return CT_OK;
}

CtResult MetalDevice::createPipelineForTarget(IRenderTarget*, IShader*, bool, bool, IPipeline** out) {
    if (out) *out = nullptr;
    setLastError("pipelines for render targets are not implemented on Metal");
    return CT_ERR_NOT_SUPPORTED;
}

CtResult MetalDevice::createRenderTarget(ISwapchain*, uint32_t, uint32_t, bool, IRenderTarget** out) {
    if (out) *out = nullptr;
    setLastError("render targets are not implemented on Metal");
    return CT_ERR_NOT_SUPPORTED;
}

CtResult MetalDevice::createBuffer(size_t size, const void* data, IBuffer** out) {
    if (!out || size == 0) return CT_ERR_INVALID_ARGUMENT;
    *out = nullptr;
    auto* buffer = new MetalBuffer(this);
    CtResult r = buffer->init(size, data);
    if (r != CT_OK) { delete buffer; return r; }
    *out = buffer;
    return CT_OK;
}

CtResult MetalBuffer::init(size_t size, const void* data) {
    buffer = [dev->device newBufferWithLength:size options:MTLResourceStorageModeShared];
    if (!buffer) { setLastError("newBufferWithLength failed"); return CT_ERR_BACKEND; }
    bufferSize = size;
    return data ? update(0, data, size) : CT_OK;
}

CtResult MetalBuffer::update(size_t offset, const void* data, size_t size) {
    if (!data || offset + size > bufferSize) return CT_ERR_INVALID_ARGUMENT;
    std::memcpy(static_cast<char*>([buffer contents]) + offset, data, size);
    return CT_OK;
}

CtResult MetalDevice::createTexture(uint32_t width, uint32_t height,
                                    const void* pixels, ITexture** out) {
    if (!out || width == 0 || height == 0) return CT_ERR_INVALID_ARGUMENT;
    *out = nullptr;
    auto* texture = new MetalTexture(this);
    CtResult r = texture->init(width, height, pixels);
    if (r != CT_OK) { delete texture; return r; }
    *out = texture;
    return CT_OK;
}

CtResult MetalTexture::init(uint32_t width, uint32_t height, const void* pixels) {
    MTLTextureDescriptor* desc = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm
                                                                                   width:width
                                                                                  height:height
                                                                               mipmapped:NO];
    desc.usage = MTLTextureUsageShaderRead;
    desc.storageMode = MTLStorageModeManaged;
    texture = [dev->device newTextureWithDescriptor:desc];
    if (!texture) { setLastError("newTextureWithDescriptor failed"); return CT_ERR_BACKEND; }
    return update(pixels, width, height);
}

CtResult MetalTexture::update(const void* pixels, uint32_t width, uint32_t height) {
    if (!pixels) return CT_ERR_INVALID_ARGUMENT;
    [texture replaceRegion:MTLRegionMake2D(0, 0, width, height)
               mipmapLevel:0
                 withBytes:pixels
               bytesPerRow:width * 4];
    texWidth = width;
    texHeight = height;
    return CT_OK;
}

CtResult MetalDevice::createPipeline(ISwapchain* swapchain, IShader* shader, IPipeline** out) {
    if (!swapchain || !shader || !out) return CT_ERR_INVALID_ARGUMENT;
    *out = nullptr;
    auto* sw = static_cast<MetalSwapchain*>(swapchain);
    auto* sh = static_cast<MetalShader*>(shader);
    auto* pipeline = new MetalPipeline(this);

    MTLVertexDescriptor* vd = [MTLVertexDescriptor vertexDescriptor];
    vd.attributes[0].format = MTLVertexFormatFloat2;
    vd.attributes[0].offset = 0;
    vd.attributes[0].bufferIndex = 0;
    vd.attributes[1].format = MTLVertexFormatFloat4;
    vd.attributes[1].offset = 8;
    vd.attributes[1].bufferIndex = 0;
    vd.attributes[2].format = MTLVertexFormatFloat2;
    vd.attributes[2].offset = 24;
    vd.attributes[2].bufferIndex = 0;
    vd.layouts[0].stride = sizeof(CtVertex);
    vd.layouts[0].stepRate = 1;
    vd.layouts[0].stepFunction = MTLVertexStepFunctionPerVertex;

    MTLRenderPipelineDescriptor* desc = [[MTLRenderPipelineDescriptor alloc] init];
    desc.vertexFunction = sh->vertex;
    desc.fragmentFunction = sh->fragment;
    desc.vertexDescriptor = vd;
    desc.colorAttachments[0].pixelFormat = sw->layer.pixelFormat;
    desc.colorAttachments[0].blendingEnabled = YES;
    desc.colorAttachments[0].sourceRGBBlendFactor = MTLBlendFactorSourceAlpha;
    desc.colorAttachments[0].destinationRGBBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
    desc.colorAttachments[0].rgbBlendOperation = MTLBlendOperationAdd;
    desc.colorAttachments[0].sourceAlphaBlendFactor = MTLBlendFactorOne;
    desc.colorAttachments[0].destinationAlphaBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
    desc.colorAttachments[0].alphaBlendOperation = MTLBlendOperationAdd;

    NSError* error = nil;
    pipeline->state = [device newRenderPipelineStateWithDescriptor:desc error:&error];
    [desc release];
    if (!pipeline->state) {
        setLastError(error ? [[error localizedDescription] UTF8String] : "newRenderPipelineState failed");
        delete pipeline;
        return CT_ERR_BACKEND;
    }
    *out = pipeline;
    return CT_OK;
}

CtResult MetalSwapchain::init() {
    NSWindow* nsWindow = static_cast<NSWindow*>(window->nativeHandle());
    NSView* content = [nsWindow contentView];
    layer = [[CAMetalLayer alloc] init];
    [layer setDevice:dev->device];
    [layer setPixelFormat:MTLPixelFormatBGRA8Unorm_sRGB];
    [layer setFramebufferOnly:YES];
    [content setWantsLayer:YES];
    [content setLayer:layer];
    [layer setContentsScale:[[NSScreen mainScreen] backingScaleFactor]];

    width = window->width();
    height = window->height();
    CGSize size = CGSizeMake(width, height);
    [layer setDrawableSize:size];

    pass = [[MTLRenderPassDescriptor alloc] init];
    return CT_OK;
}

MetalSwapchain::~MetalSwapchain() {
    if (frameVertexBuffer) [frameVertexBuffer release];
    [pass release];
    [layer removeFromSuperlayer];
    [layer release];
}

void MetalSwapchain::bindTexture(ITexture* texture) {
    auto* tex = static_cast<MetalTexture*>(texture);
    if (tex && encoder) {
        [encoder setFragmentTexture:tex->texture atIndex:0];
        [encoder setFragmentSamplerState:dev->sampler atIndex:0];
    }
}

void MetalSwapchain::setScissor(bool enable, float x, float y, float w, float h) {
    if (!encoder) return;
    MTLScissorRect rect;
    if (enable) {
        rect.x = static_cast<NSUInteger>(std::max(0.0f, x));
        rect.y = static_cast<NSUInteger>(std::max(0.0f, y));
        rect.width = static_cast<NSUInteger>(std::max(0.0f, w));
        rect.height = static_cast<NSUInteger>(std::max(0.0f, h));
    } else {
        rect.x = 0; rect.y = 0;
        rect.width = width; rect.height = height;
    }
    [encoder setScissorRect:rect];
}

CtResult MetalSwapchain::drawVertices(const void* data, size_t size, uint32_t count) {
    if (!data || count == 0 || !encoder) return CT_OK;
    if (frameVertexBuffer) { [frameVertexBuffer release]; frameVertexBuffer = nil; }
    frameVertexBuffer = [dev->device newBufferWithBytes:data
                                               length:size
                                              options:MTLResourceStorageModeShared];
    [encoder setVertexBuffer:frameVertexBuffer offset:0 atIndex:0];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:count];
    return CT_OK;
}

CtResult MetalSwapchain::beginFrame() {
    drawable = [layer nextDrawable];
    if (!drawable) return CT_ERR_PRESENT;
    commandBuffer = [dev->queue commandBuffer];
    return CT_OK;
}

CtResult MetalSwapchain::beginPass(float r, float g, float b, float a) {
    if (!drawable || !commandBuffer) return CT_ERR_BACKEND;
    pass.colorAttachments[0].texture = drawable.texture;
    pass.colorAttachments[0].loadAction = MTLLoadActionClear;
    pass.colorAttachments[0].storeAction = MTLStoreActionStore;
    pass.colorAttachments[0].clearColor = MTLClearColorMake(r, g, b, a);
    encoder = [commandBuffer renderCommandEncoderWithDescriptor:pass];
    if (!encoder) return CT_ERR_BACKEND;

    MTLViewport vp{ 0.0, 0.0, static_cast<double>(width), static_cast<double>(height), 0.0, 1.0 };
    MTLScissorRect sc{ 0, 0, static_cast<NSUInteger>(width), static_cast<NSUInteger>(height) };
    [encoder setViewport:vp];
    [encoder setScissorRect:sc];
    currentPipeline = nullptr;
    return CT_OK;
}

void MetalSwapchain::bindPipeline(IPipeline* pipeline) {
    currentPipeline = static_cast<MetalPipeline*>(pipeline);
    if (currentPipeline) [encoder setRenderPipelineState:currentPipeline->state];
}

void MetalSwapchain::draw(uint32_t vertexCount, uint32_t instanceCount) {
    if (currentPipeline) {
        [encoder drawPrimitives:MTLPrimitiveTypeTriangle
                    vertexStart:0
                    vertexCount:vertexCount
                  instanceCount:instanceCount];
    }
}

void MetalSwapchain::endPass() {
    if (encoder) { [encoder endEncoding]; encoder = nil; }
}

CtResult MetalSwapchain::present(bool) {
    if (!commandBuffer || !drawable) return CT_ERR_BACKEND;
    [commandBuffer presentDrawable:drawable];
    [commandBuffer commit];
    if (frameVertexBuffer) { [frameVertexBuffer release]; frameVertexBuffer = nil; }
    commandBuffer = nil;
    drawable = nil;
    return CT_OK;
}

void MetalSwapchain::getSize(uint32_t& w, uint32_t& h) const { w = width; h = height; }

CtResult createMetalDevice(IDevice** out) {
    if (!out) return CT_ERR_INVALID_ARGUMENT;
    auto* dev = new MetalDevice();
    CtResult r = dev->init();
    if (r != CT_OK) { delete dev; return r; }
    *out = dev;
    return CT_OK;
}

} // namespace cetus::metal

#endif // __APPLE__
