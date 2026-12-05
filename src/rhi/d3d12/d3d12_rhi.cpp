#include <initguid.h>
#include "d3d12_rhi.h"
#include "core/cetus_internal.h"
#include <cstdio>
#include <cstring>

#ifdef _WIN32

#include <dxgidebug.h>

namespace cetus::d3d12 {
namespace {

CtResult hrCheck(HRESULT hr, const char* what) {
    if (SUCCEEDED(hr)) return CT_OK;
    char buf[256];
    std::snprintf(buf, sizeof(buf), "%s failed (HRESULT 0x%08X)", what, static_cast<unsigned>(hr));
    setLastError(buf);
    logMessage(CT_LOG_ERROR, buf);
    return CT_ERR_BACKEND;
}

void dumpDxgiMessages() {
    HMODULE mod = LoadLibraryW(L"dxgi.dll");
    if (!mod) return;
    using GetDebugFn = HRESULT (WINAPI*)(UINT, REFIID, void**);
    GetDebugFn getDebug = nullptr;
    FARPROC raw = GetProcAddress(mod, "DXGIGetDebugInterface1");
    if (!raw) return;
    std::memcpy(&getDebug, &raw, sizeof(getDebug));
    IDXGIInfoQueue* queue = nullptr;
    if (FAILED(getDebug(0, IID_IDXGIInfoQueue, reinterpret_cast<void**>(&queue)))) return;
    const UINT64 count = queue->GetNumStoredMessages(DXGI_DEBUG_ALL);
    for (UINT64 i = 0; i < count; ++i) {
        SIZE_T length = 0;
        if (FAILED(queue->GetMessage(DXGI_DEBUG_ALL, i, nullptr, &length))) continue;
        std::vector<char> buffer(length);
        auto* message = reinterpret_cast<DXGI_INFO_QUEUE_MESSAGE*>(buffer.data());
        if (FAILED(queue->GetMessage(DXGI_DEBUG_ALL, i, message, &length))) continue;
        std::string text(message->pDescription, message->DescriptionByteLength);
        logMessage(CT_LOG_ERROR, text.c_str());
    }
    queue->ClearStoredMessages(DXGI_DEBUG_ALL);
    queue->Release();
}

D3D12_CPU_DESCRIPTOR_HANDLE rtvAt(ID3D12DescriptorHeap* heap, uint32_t index, uint32_t stride) {
    D3D12_CPU_DESCRIPTOR_HANDLE h = heap->GetCPUDescriptorHandleForHeapStart();
    h.ptr += static_cast<SIZE_T>(index) * stride;
    return h;
}

} // namespace

// ---------------- D3D12Device ----------------

CtResult D3D12Device::init() {
    CtResult r = hrCheck(CreateDXGIFactory2(0, IID_IDXGIFactory4,
        reinterpret_cast<void**>(factory.addressOf())), "CreateDXGIFactory2");
    if (r != CT_OK) return r;

    // Target Direct3D 12.1. No 12.2+ APIs or Agility SDK features are used.
    const D3D_FEATURE_LEVEL levels[] = {
        D3D_FEATURE_LEVEL_12_1,
        D3D_FEATURE_LEVEL_12_0,
        D3D_FEATURE_LEVEL_11_1,
        D3D_FEATURE_LEVEL_11_0,
    };
    D3D_FEATURE_LEVEL selectedLevel = D3D_FEATURE_LEVEL_11_0;
    for (auto level : levels) {
        for (UINT i = 0; i < 16; ++i) {
            ComPtr<IDXGIAdapter1> candidate;
            if (FAILED(factory->EnumAdapters1(i, candidate.addressOf()))) break;
            if (SUCCEEDED(D3D12CreateDevice(candidate.get(), level, IID_ID3D12Device,
                    reinterpret_cast<void**>(device.addressOf())))) {
                selectedLevel = level;
                break;
            }
        }
        if (device) break;
    }
    if (!device) { setLastError("D3D12CreateDevice failed on all adapters"); return CT_ERR_BACKEND; }

    const char* levelName = "11.0";
    if (selectedLevel == D3D_FEATURE_LEVEL_12_1) levelName = "12.1";
    else if (selectedLevel == D3D_FEATURE_LEVEL_12_0) levelName = "12.0";
    else if (selectedLevel == D3D_FEATURE_LEVEL_11_1) levelName = "11.1";
    logMessage(CT_LOG_INFO, (std::string("D3D12 feature level: ") + levelName).c_str());

    D3D12_COMMAND_QUEUE_DESC qd{};
    qd.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    qd.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;
    qd.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
    r = hrCheck(device->CreateCommandQueue(&qd, IID_ID3D12CommandQueue,
        reinterpret_cast<void**>(queue.addressOf())), "CreateCommandQueue");
    if (r != CT_OK) return r;

    r = hrCheck(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,
        IID_ID3D12CommandAllocator, reinterpret_cast<void**>(uploadAllocator.addressOf())),
        "CreateCommandAllocator (upload)");
    if (r != CT_OK) return r;
    r = hrCheck(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT,
        uploadAllocator.get(), nullptr, IID_ID3D12GraphicsCommandList,
        reinterpret_cast<void**>(uploadList.addressOf())), "CreateCommandList (upload)");
    if (r != CT_OK) return r;
    uploadList->Close();
    r = hrCheck(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_ID3D12Fence,
        reinterpret_cast<void**>(uploadFence.addressOf())), "CreateFence (upload)");
    if (r != CT_OK) return r;
    uploadEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (!uploadEvent) { setLastError("CreateEventW (upload) failed"); return CT_ERR_PLATFORM; }

    logMessage(CT_LOG_INFO, "D3D12 device initialized");
    return CT_OK;
}

D3D12Device::~D3D12Device() {
    if (uploadEvent) CloseHandle(uploadEvent);
}

CtResult D3D12Device::createSwapchain(IWindowRHI* window, ISwapchain** out) {
    if (!window || !out) return CT_ERR_INVALID_ARGUMENT;
    auto* sw = new D3D12Swapchain(this, window);
    CtResult r = sw->init();
    if (r != CT_OK) { delete sw; return r; }
    *out = sw;
    return CT_OK;
}

CtResult D3D12Device::createShader(const void* vsCode, size_t vsSize,
                                   const void* fsCode, size_t fsSize,
                                   CtShaderFormat format, IShader** out) {
    if (!vsCode || !fsCode || !out) return CT_ERR_INVALID_ARGUMENT;
    *out = nullptr;
    if (format != CT_SHADER_DXIL) {
        setLastError("D3D12 backend requires DXIL shaders (compile HLSL with DXC without -spirv)");
        return CT_ERR_NOT_SUPPORTED;
    }

    auto* shader = new D3D12Shader(this);
    CtResult r = hrCheck(D3DCreateBlob(vsSize, shader->vertex.addressOf()), "D3DCreateBlob (vertex)");
    if (r != CT_OK) { delete shader; return r; }
    std::memcpy(shader->vertex->GetBufferPointer(), vsCode, vsSize);

    r = hrCheck(D3DCreateBlob(fsSize, shader->fragment.addressOf()), "D3DCreateBlob (fragment)");
    if (r != CT_OK) { delete shader; return r; }
    std::memcpy(shader->fragment->GetBufferPointer(), fsCode, fsSize);

    *out = shader;
    return CT_OK;
}

CtResult D3D12Device::createPipeline(ISwapchain* swapchain, IShader* shader, IPipeline** out) {
    if (!swapchain || !shader || !out) return CT_ERR_INVALID_ARGUMENT;
    *out = nullptr;
    auto* sw = static_cast<D3D12Swapchain*>(swapchain);
    auto* sh = static_cast<D3D12Shader*>(shader);
    auto* pipeline = new D3D12Pipeline(this);

    D3D12_DESCRIPTOR_RANGE range{};
    range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    range.NumDescriptors = 1;
    range.BaseShaderRegister = 0;
    range.RegisterSpace = 0;
    range.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

    D3D12_ROOT_PARAMETER rootParam{};
    rootParam.ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    rootParam.DescriptorTable.NumDescriptorRanges = 1;
    rootParam.DescriptorTable.pDescriptorRanges = &range;
    rootParam.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

    D3D12_STATIC_SAMPLER_DESC staticSampler{};
    staticSampler.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
    staticSampler.AddressU = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    staticSampler.AddressV = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    staticSampler.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    staticSampler.ShaderRegister = 0;
    staticSampler.RegisterSpace = 0;
    staticSampler.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

    D3D12_ROOT_SIGNATURE_DESC rsDesc{};
    rsDesc.NumParameters = 1;
    rsDesc.pParameters = &rootParam;
    rsDesc.NumStaticSamplers = 1;
    rsDesc.pStaticSamplers = &staticSampler;
    rsDesc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
    ComPtr<ID3DBlob> sig, errors;
    CtResult r = hrCheck(D3D12SerializeRootSignature(&rsDesc, D3D_ROOT_SIGNATURE_VERSION_1,
        sig.addressOf(), errors.addressOf()), "D3D12SerializeRootSignature");
    if (r != CT_OK) { delete pipeline; return r; }

    r = hrCheck(device->CreateRootSignature(0, sig->GetBufferPointer(), sig->GetBufferSize(),
        IID_ID3D12RootSignature, reinterpret_cast<void**>(pipeline->rootSignature.addressOf())),
        "CreateRootSignature");
    if (r != CT_OK) { delete pipeline; return r; }

    D3D12_INPUT_ELEMENT_DESC inputElements[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0,
          D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
        { "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 8,
          D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 24,
          D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
    };

    D3D12_GRAPHICS_PIPELINE_STATE_DESC pso{};
    pso.pRootSignature = pipeline->rootSignature.get();
    pso.InputLayout = { inputElements, 3 };
    pso.VS = { sh->vertex->GetBufferPointer(), sh->vertex->GetBufferSize() };
    pso.PS = { sh->fragment->GetBufferPointer(), sh->fragment->GetBufferSize() };
    pso.BlendState.RenderTarget[0].BlendEnable = TRUE;
    pso.BlendState.RenderTarget[0].SrcBlend = D3D12_BLEND_SRC_ALPHA;
    pso.BlendState.RenderTarget[0].DestBlend = D3D12_BLEND_INV_SRC_ALPHA;
    pso.BlendState.RenderTarget[0].BlendOp = D3D12_BLEND_OP_ADD;
    pso.BlendState.RenderTarget[0].SrcBlendAlpha = D3D12_BLEND_ONE;
    pso.BlendState.RenderTarget[0].DestBlendAlpha = D3D12_BLEND_INV_SRC_ALPHA;
    pso.BlendState.RenderTarget[0].BlendOpAlpha = D3D12_BLEND_OP_ADD;
    pso.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
    pso.SampleMask = UINT_MAX;
    pso.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
    pso.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
    pso.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    pso.NumRenderTargets = 1;
    pso.RTVFormats[0] = sw->format;
    pso.SampleDesc.Count = 1;

    r = hrCheck(device->CreateGraphicsPipelineState(&pso, IID_ID3D12PipelineState,
        reinterpret_cast<void**>(pipeline->pipelineState.addressOf())), "CreateGraphicsPipelineState");
    if (r != CT_OK) { delete pipeline; return r; }

    *out = pipeline;
    return CT_OK;
}

CtResult D3D12Device::createPipelineForTarget(IRenderTarget* target, IShader* shader,
                                              bool use3D, bool depthTest, IPipeline** out) {
    if (!target || !shader || !out) return CT_ERR_INVALID_ARGUMENT;
    *out = nullptr;
    auto* rt = static_cast<D3D12RenderTarget*>(target);
    auto* sh = static_cast<D3D12Shader*>(shader);
    if (depthTest && !rt->hasDepth) {
        setLastError("D3D12: depth test requires a depth render target");
        return CT_ERR_INVALID_ARGUMENT;
    }

    auto* pipeline = new D3D12Pipeline(this);
    D3D12_DESCRIPTOR_RANGE range{};
    range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    range.NumDescriptors = 1;
    range.BaseShaderRegister = 0;
    range.RegisterSpace = 0;
    range.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;
    D3D12_ROOT_PARAMETER rootParam{};
    rootParam.ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    rootParam.DescriptorTable.NumDescriptorRanges = 1;
    rootParam.DescriptorTable.pDescriptorRanges = &range;
    rootParam.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    D3D12_STATIC_SAMPLER_DESC staticSampler{};
    staticSampler.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
    staticSampler.AddressU = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    staticSampler.AddressV = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    staticSampler.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    staticSampler.ShaderRegister = 0;
    staticSampler.RegisterSpace = 0;
    staticSampler.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    D3D12_ROOT_SIGNATURE_DESC rsDesc{};
    rsDesc.NumParameters = 1;
    rsDesc.pParameters = &rootParam;
    rsDesc.NumStaticSamplers = 1;
    rsDesc.pStaticSamplers = &staticSampler;
    rsDesc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
    ComPtr<ID3DBlob> sig, errors;
    CtResult r = hrCheck(D3D12SerializeRootSignature(&rsDesc, D3D_ROOT_SIGNATURE_VERSION_1,
        sig.addressOf(), errors.addressOf()), "D3D12SerializeRootSignature (target)");
    if (r != CT_OK) { delete pipeline; return r; }
    r = hrCheck(device->CreateRootSignature(0, sig->GetBufferPointer(), sig->GetBufferSize(),
        IID_ID3D12RootSignature, reinterpret_cast<void**>(pipeline->rootSignature.addressOf())),
        "CreateRootSignature (target)");
    if (r != CT_OK) { delete pipeline; return r; }

    D3D12_INPUT_ELEMENT_DESC inputElements[3]{};
    if (use3D) {
        inputElements[0] = { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0,
                             D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 };
        inputElements[1] = { "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 12,
                             D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 };
        inputElements[2] = { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 28,
                             D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 };
    } else {
        inputElements[0] = { "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0,
                             D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 };
        inputElements[1] = { "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 8,
                             D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 };
        inputElements[2] = { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 24,
                             D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 };
    }

    D3D12_GRAPHICS_PIPELINE_STATE_DESC pso{};
    pso.pRootSignature = pipeline->rootSignature.get();
    pso.InputLayout = { inputElements, 3 };
    pso.VS = { sh->vertex->GetBufferPointer(), sh->vertex->GetBufferSize() };
    pso.PS = { sh->fragment->GetBufferPointer(), sh->fragment->GetBufferSize() };
    pso.BlendState.RenderTarget[0].BlendEnable = TRUE;
    pso.BlendState.RenderTarget[0].SrcBlend = D3D12_BLEND_SRC_ALPHA;
    pso.BlendState.RenderTarget[0].DestBlend = D3D12_BLEND_INV_SRC_ALPHA;
    pso.BlendState.RenderTarget[0].BlendOp = D3D12_BLEND_OP_ADD;
    pso.BlendState.RenderTarget[0].SrcBlendAlpha = D3D12_BLEND_ONE;
    pso.BlendState.RenderTarget[0].DestBlendAlpha = D3D12_BLEND_INV_SRC_ALPHA;
    pso.BlendState.RenderTarget[0].BlendOpAlpha = D3D12_BLEND_OP_ADD;
    pso.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
    pso.DepthStencilState.DepthEnable = depthTest ? TRUE : FALSE;
    pso.DepthStencilState.DepthWriteMask = depthTest ? D3D12_DEPTH_WRITE_MASK_ALL : D3D12_DEPTH_WRITE_MASK_ZERO;
    pso.DepthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_LESS;
    pso.DSVFormat = rt->hasDepth ? DXGI_FORMAT_D32_FLOAT : DXGI_FORMAT_UNKNOWN;
    pso.SampleMask = UINT_MAX;
    pso.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
    pso.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
    pso.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    pso.NumRenderTargets = 1;
    pso.RTVFormats[0] = rt->format;
    pso.SampleDesc.Count = 1;
    r = hrCheck(device->CreateGraphicsPipelineState(&pso, IID_ID3D12PipelineState,
        reinterpret_cast<void**>(pipeline->pipelineState.addressOf())), "CreateGraphicsPipelineState (target)");
    if (r != CT_OK) { delete pipeline; return r; }
    *out = pipeline;
    return CT_OK;
}

void D3D12Device::waitIdle() {
    ++uploadFenceValue;
    if (FAILED(queue->Signal(uploadFence.get(), uploadFenceValue))) return;
    if (uploadFence->GetCompletedValue() < uploadFenceValue) {
        uploadFence->SetEventOnCompletion(uploadFenceValue, uploadEvent);
        WaitForSingleObject(uploadEvent, INFINITE);
    }
}

CtResult D3D12Device::createRenderTarget(ISwapchain* swapchain, uint32_t width, uint32_t height, bool depth, IRenderTarget** out) {
    if (!swapchain || !out || width == 0 || height == 0) return CT_ERR_INVALID_ARGUMENT;
    *out = nullptr;
    auto* target = new D3D12RenderTarget(this, static_cast<D3D12Swapchain*>(swapchain), width, height, depth);
    CtResult r = target->init();
    if (r != CT_OK) { delete target; return r; }
    *out = target;
    return CT_OK;
}

CtResult D3D12Device::createBuffer(size_t size, const void* data, IBuffer** out) {
    if (!out || size == 0) return CT_ERR_INVALID_ARGUMENT;
    *out = nullptr;
    auto* buffer = new D3D12Buffer(this);
    CtResult r = buffer->init(size, data);
    if (r != CT_OK) { delete buffer; return r; }
    *out = buffer;
    return CT_OK;
}

D3D12Buffer::~D3D12Buffer() {
    if (mapped && resource) resource->Unmap(0, nullptr);
}

CtResult D3D12Buffer::init(size_t size, const void* data) {
    D3D12_HEAP_PROPERTIES heap{};
    heap.Type = D3D12_HEAP_TYPE_UPLOAD;
    heap.CreationNodeMask = 1;
    heap.VisibleNodeMask = 1;
    D3D12_RESOURCE_DESC desc{};
    desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    desc.Width = static_cast<UINT64>(size);
    desc.Height = 1;
    desc.DepthOrArraySize = 1;
    desc.MipLevels = 1;
    desc.Format = DXGI_FORMAT_UNKNOWN;
    desc.SampleDesc.Count = 1;
    desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    CtResult r = hrCheck(dev->device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE,
        &desc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_ID3D12Resource,
        reinterpret_cast<void**>(resource.addressOf())), "CreateCommittedResource (buffer)");
    if (r != CT_OK) return r;
    D3D12_RANGE range{ 0, 0 };
    r = hrCheck(resource->Map(0, &range, &mapped), "Map resource buffer");
    if (r != CT_OK) return r;
    bufferSize = size;
    return data ? update(0, data, size) : CT_OK;
}

CtResult D3D12Buffer::update(size_t offset, const void* data, size_t size) {
    if (!data || !mapped || offset + size > bufferSize) return CT_ERR_INVALID_ARGUMENT;
    std::memcpy(static_cast<char*>(mapped) + offset, data, size);
    return CT_OK;
}

CtResult D3D12Device::createTexture(uint32_t width, uint32_t height,
                                    const void* pixels, ITexture** out) {
    if (!out || width == 0 || height == 0) return CT_ERR_INVALID_ARGUMENT;
    *out = nullptr;
    auto* texture = new D3D12Texture(this);
    CtResult r = texture->init(width, height, pixels);
    if (r != CT_OK) { delete texture; return r; }
    *out = texture;
    return CT_OK;
}

// ---------------- D3D12Texture ----------------

D3D12Texture::~D3D12Texture() = default;

CtResult D3D12Texture::init(uint32_t width, uint32_t height, const void* pixels) {
    texWidth = width;
    texHeight = height;

    D3D12_HEAP_PROPERTIES heap{};
    heap.Type = D3D12_HEAP_TYPE_DEFAULT;
    heap.CreationNodeMask = 1;
    heap.VisibleNodeMask = 1;
    D3D12_RESOURCE_DESC desc{};
    desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    desc.Width = width;
    desc.Height = height;
    desc.DepthOrArraySize = 1;
    desc.MipLevels = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    desc.Flags = D3D12_RESOURCE_FLAG_NONE;

    CtResult r = hrCheck(dev->device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE,
        &desc, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_ID3D12Resource,
        reinterpret_cast<void**>(resource.addressOf())), "CreateCommittedResource (texture)");
    if (r != CT_OK) return r;

    D3D12_DESCRIPTOR_HEAP_DESC heapDesc{};
    heapDesc.NumDescriptors = 1;
    heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    r = hrCheck(dev->device->CreateDescriptorHeap(&heapDesc, IID_ID3D12DescriptorHeap,
        reinterpret_cast<void**>(srvHeap.addressOf())), "CreateDescriptorHeap (SRV)");
    if (r != CT_OK) return r;

    D3D12_SHADER_RESOURCE_VIEW_DESC srv{};
    srv.Format = desc.Format;
    srv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    srv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    srv.Texture2D.MipLevels = 1;
    dev->device->CreateShaderResourceView(resource.get(), &srv,
        srvHeap->GetCPUDescriptorHandleForHeapStart());
    return update(pixels, width, height);
}

CtResult D3D12Texture::update(const void* pixels, uint32_t width, uint32_t height) {
    if (!pixels) return CT_ERR_INVALID_ARGUMENT;
    const UINT rowPitch = (width * 4 + 255) & ~255u;

    D3D12_HEAP_PROPERTIES heap{};
    heap.Type = D3D12_HEAP_TYPE_UPLOAD;
    heap.CreationNodeMask = 1;
    heap.VisibleNodeMask = 1;
    D3D12_RESOURCE_DESC desc{};
    desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    desc.Width = static_cast<UINT64>(rowPitch) * height;
    desc.Height = 1;
    desc.DepthOrArraySize = 1;
    desc.MipLevels = 1;
    desc.Format = DXGI_FORMAT_UNKNOWN;
    desc.SampleDesc.Count = 1;
    desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

    CtResult r = hrCheck(dev->device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE,
        &desc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_ID3D12Resource,
        reinterpret_cast<void**>(upload.addressOf())), "CreateCommittedResource (texture upload)");
    if (r != CT_OK) return r;

    D3D12_RANGE readRange{ 0, 0 };
    void* mapped = nullptr;
    r = hrCheck(upload->Map(0, &readRange, &mapped), "Map texture upload");
    if (r != CT_OK) return r;
    for (uint32_t y = 0; y < height; ++y) {
        std::memcpy(static_cast<char*>(mapped) + static_cast<size_t>(y) * rowPitch,
                    static_cast<const char*>(pixels) + static_cast<size_t>(y) * width * 4,
                    static_cast<size_t>(width) * 4);
    }
    upload->Unmap(0, nullptr);

    r = hrCheck(dev->uploadAllocator->Reset(), "Reset upload allocator");
    if (r != CT_OK) return r;
    r = hrCheck(dev->uploadList->Reset(dev->uploadAllocator.get(), nullptr), "Reset upload list");
    if (r != CT_OK) return r;

    D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint{};
    footprint.Offset = 0;
    footprint.Footprint.Width = width;
    footprint.Footprint.Height = height;
    footprint.Footprint.Depth = 1;
    footprint.Footprint.RowPitch = rowPitch;
    footprint.Footprint.Format = DXGI_FORMAT_R8G8B8A8_UNORM;

    D3D12_TEXTURE_COPY_LOCATION src{};
    src.pResource = upload.get();
    src.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    src.PlacedFootprint = footprint;
    D3D12_TEXTURE_COPY_LOCATION dst{};
    dst.pResource = resource.get();
    dst.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    dst.SubresourceIndex = 0;
    dev->uploadList->CopyTextureRegion(&dst, 0, 0, 0, &src, nullptr);

    D3D12_RESOURCE_BARRIER barrier{};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition.pResource = resource.get();
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    dev->uploadList->ResourceBarrier(1, &barrier);
    dev->uploadList->Close();

    ID3D12CommandList* lists[] = { dev->uploadList.get() };
    dev->queue->ExecuteCommandLists(1, lists);
    ++dev->uploadFenceValue;
    r = hrCheck(dev->queue->Signal(dev->uploadFence.get(), dev->uploadFenceValue), "Signal upload fence");
    if (r != CT_OK) return r;
    if (dev->uploadFence->GetCompletedValue() < dev->uploadFenceValue) {
        dev->uploadFence->SetEventOnCompletion(dev->uploadFenceValue, dev->uploadEvent);
        WaitForSingleObject(dev->uploadEvent, INFINITE);
    }
    texWidth = width;
    texHeight = height;
    return CT_OK;
}

// ---------------- D3D12RenderTarget ----------------

CtResult D3D12RenderTarget::init() {
    format = swapchain->format;
    D3D12_HEAP_PROPERTIES heap{};
    heap.Type = D3D12_HEAP_TYPE_DEFAULT;
    heap.CreationNodeMask = 1;
    heap.VisibleNodeMask = 1;
    D3D12_RESOURCE_DESC desc{};
    desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    desc.Width = texWidth;
    desc.Height = texHeight;
    desc.DepthOrArraySize = 1;
    desc.MipLevels = 1;
    desc.Format = format;
    desc.SampleDesc.Count = 1;
    desc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
    desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
    D3D12_CLEAR_VALUE clear{};
    clear.Format = format;
    clear.Color[3] = 1.0f;
    CtResult r = hrCheck(dev->device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE,
        &desc, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, &clear, IID_ID3D12Resource,
        reinterpret_cast<void**>(resource.addressOf())), "CreateCommittedResource (render target)");
    if (r != CT_OK) return r;

    D3D12_DESCRIPTOR_HEAP_DESC srvHeapDesc{};
    srvHeapDesc.NumDescriptors = 1;
    srvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    srvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    r = hrCheck(dev->device->CreateDescriptorHeap(&srvHeapDesc, IID_ID3D12DescriptorHeap,
        reinterpret_cast<void**>(srvHeap.addressOf())), "CreateDescriptorHeap (render target SRV)");
    if (r != CT_OK) return r;
    D3D12_SHADER_RESOURCE_VIEW_DESC srv{};
    srv.Format = format;
    srv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    srv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    srv.Texture2D.MipLevels = 1;
    dev->device->CreateShaderResourceView(resource.get(), &srv, srvHeap->GetCPUDescriptorHandleForHeapStart());

    D3D12_DESCRIPTOR_HEAP_DESC rtvHeapDesc{};
    rtvHeapDesc.NumDescriptors = 1;
    rtvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    r = hrCheck(dev->device->CreateDescriptorHeap(&rtvHeapDesc, IID_ID3D12DescriptorHeap,
        reinterpret_cast<void**>(rtvHeap.addressOf())), "CreateDescriptorHeap (render target RTV)");
    if (r != CT_OK) return r;
    dev->device->CreateRenderTargetView(resource.get(), nullptr, rtvHeap->GetCPUDescriptorHandleForHeapStart());

    if (hasDepth) {
        D3D12_RESOURCE_DESC depthDesc{};
        depthDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        depthDesc.Width = texWidth;
        depthDesc.Height = texHeight;
        depthDesc.DepthOrArraySize = 1;
        depthDesc.MipLevels = 1;
        depthDesc.Format = DXGI_FORMAT_D32_FLOAT;
        depthDesc.SampleDesc.Count = 1;
        depthDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
        depthDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;
        D3D12_CLEAR_VALUE depthClear{};
        depthClear.Format = DXGI_FORMAT_D32_FLOAT;
        depthClear.DepthStencil.Depth = 1.0f;
        r = hrCheck(dev->device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE,
            &depthDesc, D3D12_RESOURCE_STATE_DEPTH_WRITE, &depthClear, IID_ID3D12Resource,
            reinterpret_cast<void**>(depth.addressOf())), "CreateCommittedResource (depth target)");
        if (r != CT_OK) return r;
        D3D12_DESCRIPTOR_HEAP_DESC dsvDesc{};
        dsvDesc.NumDescriptors = 1;
        dsvDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
        r = hrCheck(dev->device->CreateDescriptorHeap(&dsvDesc, IID_ID3D12DescriptorHeap,
            reinterpret_cast<void**>(dsvHeap.addressOf())), "CreateDescriptorHeap (depth DSV)");
        if (r != CT_OK) return r;
        dev->device->CreateDepthStencilView(depth.get(), nullptr, dsvHeap->GetCPUDescriptorHandleForHeapStart());
        depthState = D3D12_RESOURCE_STATE_DEPTH_WRITE;
    }
    state = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
    return CT_OK;
}

D3D12RenderTarget::~D3D12RenderTarget() {
    if (vertexMapped && vertex) vertex->Unmap(0, nullptr);
    dev->waitIdle();
}

CtResult D3D12RenderTarget::beginPass(float r, float g, float b, float a) {
    if (!swapchain->recording || !swapchain->commandList) return CT_ERR_BACKEND;
    auto* commandList = swapchain->commandList.get();
    D3D12_RESOURCE_BARRIER barrier{};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition.pResource = resource.get();
    barrier.Transition.StateBefore = state;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    if (state != D3D12_RESOURCE_STATE_RENDER_TARGET) commandList->ResourceBarrier(1, &barrier);
    D3D12_CPU_DESCRIPTOR_HANDLE rtv = rtvHeap->GetCPUDescriptorHandleForHeapStart();
    D3D12_CPU_DESCRIPTOR_HANDLE* dsv = nullptr;
    D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle{};
    if (hasDepth) {
        dsvHandle = dsvHeap->GetCPUDescriptorHandleForHeapStart();
        dsv = &dsvHandle;
        if (depthState != D3D12_RESOURCE_STATE_DEPTH_WRITE) {
            D3D12_RESOURCE_BARRIER depthBarrier{};
            depthBarrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
            depthBarrier.Transition.pResource = depth.get();
            depthBarrier.Transition.StateBefore = depthState;
            depthBarrier.Transition.StateAfter = D3D12_RESOURCE_STATE_DEPTH_WRITE;
            depthBarrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
            commandList->ResourceBarrier(1, &depthBarrier);
            depthState = D3D12_RESOURCE_STATE_DEPTH_WRITE;
        }
    }
    commandList->OMSetRenderTargets(1, &rtv, FALSE, dsv);
    const float clearColor[4] = { r, g, b, a };
    commandList->ClearRenderTargetView(rtv, clearColor, 0, nullptr);
    if (hasDepth) commandList->ClearDepthStencilView(dsvHandle, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);
    D3D12_VIEWPORT vp{ 0.f, 0.f, static_cast<float>(texWidth), static_cast<float>(texHeight), 0.f, 1.f };
    D3D12_RECT sc{ 0, 0, static_cast<LONG>(texWidth), static_cast<LONG>(texHeight) };
    commandList->RSSetViewports(1, &vp);
    commandList->RSSetScissorRects(1, &sc);
    currentPipeline = nullptr;
    rendering = true;
    state = D3D12_RESOURCE_STATE_RENDER_TARGET;
    return CT_OK;
}

void D3D12RenderTarget::bindPipeline(IPipeline* pipeline) {
    currentPipeline = static_cast<D3D12Pipeline*>(pipeline);
    auto* commandList = swapchain->commandList.get();
    if (currentPipeline && commandList) {
        commandList->SetGraphicsRootSignature(currentPipeline->rootSignature.get());
        commandList->SetPipelineState(currentPipeline->pipelineState.get());
    }
}

void D3D12RenderTarget::bindTexture(ITexture* texture) {
    auto* commandList = swapchain->commandList.get();
    if (!commandList) return;
    ID3D12DescriptorHeap* heap = nullptr;
    D3D12_GPU_DESCRIPTOR_HANDLE gpu{};
    if (auto* tex = dynamic_cast<D3D12Texture*>(texture)) {
        heap = tex->srvHeap.get(); gpu = tex->srvHeap->GetGPUDescriptorHandleForHeapStart();
    } else if (auto* target = dynamic_cast<D3D12RenderTarget*>(texture)) {
        heap = target->srvHeap.get(); gpu = target->srvHeap->GetGPUDescriptorHandleForHeapStart();
    }
    if (!heap) return;
    ID3D12DescriptorHeap* heaps[] = { heap };
    commandList->SetDescriptorHeaps(1, heaps);
    commandList->SetGraphicsRootDescriptorTable(0, gpu);
}

void D3D12RenderTarget::draw(uint32_t vertexCount, uint32_t instanceCount) {
    auto* commandList = swapchain->commandList.get();
    if (currentPipeline && commandList) {
        commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        commandList->DrawInstanced(vertexCount, instanceCount, 0, 0);
    }
}

CtResult D3D12RenderTarget::drawVertices(const void* data, size_t size, uint32_t count) {
    if (!data || count == 0) return CT_OK;
    auto* commandList = swapchain->commandList.get();
    if (!commandList) return CT_ERR_BACKEND;
    if (size > vertexCapacity) {
        if (vertexMapped && vertex) vertex->Unmap(0, nullptr);
        vertex = ComPtr<ID3D12Resource>();
        vertexMapped = nullptr;
        D3D12_HEAP_PROPERTIES heap{};
        heap.Type = D3D12_HEAP_TYPE_UPLOAD;
        heap.CreationNodeMask = 1;
        heap.VisibleNodeMask = 1;
        D3D12_RESOURCE_DESC desc{};
        desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        desc.Width = size;
        desc.Height = 1;
        desc.DepthOrArraySize = 1;
        desc.MipLevels = 1;
        desc.Format = DXGI_FORMAT_UNKNOWN;
        desc.SampleDesc.Count = 1;
        desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        CtResult r = hrCheck(dev->device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE,
            &desc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_ID3D12Resource,
            reinterpret_cast<void**>(vertex.addressOf())), "CreateCommittedResource (render target vertex)");
        if (r != CT_OK) return r;
        D3D12_RANGE range{ 0, 0 };
        r = hrCheck(vertex->Map(0, &range, &vertexMapped), "Map render target vertex");
        if (r != CT_OK) return r;
        vertexCapacity = size;
    }
    std::memcpy(vertexMapped, data, size);
    D3D12_VERTEX_BUFFER_VIEW view{};
    view.BufferLocation = vertex->GetGPUVirtualAddress();
    view.SizeInBytes = static_cast<UINT>(size);
    view.StrideInBytes = count ? static_cast<UINT>(size / count) : sizeof(CtVertex);
    commandList->IASetVertexBuffers(0, 1, &view);
    draw(count, 1);
    return CT_OK;
}

void D3D12RenderTarget::endPass() {
    if (!rendering || !swapchain->commandList) return;
    D3D12_RESOURCE_BARRIER barrier{};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition.pResource = resource.get();
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    swapchain->commandList->ResourceBarrier(1, &barrier);
    auto* commandList = swapchain->commandList.get();
    CtResult r = hrCheck(commandList->Close(), "Close command list (render target)");
    if (r != CT_OK) { dumpDxgiMessages(); return; }
    ID3D12CommandList* lists[] = { commandList };
    dev->queue->ExecuteCommandLists(1, lists);
    ++swapchain->fenceValue;
    if (FAILED(dev->queue->Signal(swapchain->fence.get(), swapchain->fenceValue))) return;
    if (swapchain->fence->GetCompletedValue() < swapchain->fenceValue) {
        swapchain->fence->SetEventOnCompletion(swapchain->fenceValue, swapchain->fenceEvent);
        WaitForSingleObject(swapchain->fenceEvent, INFINITE);
    }
    const uint32_t index = swapchain->swapchain->GetCurrentBackBufferIndex();
    if (SUCCEEDED(swapchain->allocators[index]->Reset()) &&
        SUCCEEDED(commandList->Reset(swapchain->allocators[index], nullptr))) {
        swapchain->recording = true;
    }
    rendering = false;
    state = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
    currentPipeline = nullptr;
}

void D3D12RenderTarget::getSize(uint32_t& width, uint32_t& height) const {
    width = texWidth; height = texHeight;
}

CtResult D3D12RenderTarget::readPixels(void* outPixels, size_t size) {
    if (!outPixels || size < static_cast<size_t>(texWidth) * texHeight * 4) return CT_ERR_INVALID_ARGUMENT;
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint{};
    UINT rows = 0;
    UINT64 rowSize = 0, required = 0;
    const D3D12_RESOURCE_DESC desc = resource->GetDesc();
    dev->device->GetCopyableFootprints(&desc, 0, 1, 0, &footprint, &rows, &rowSize, &required);

    D3D12_HEAP_PROPERTIES heap{};
    heap.Type = D3D12_HEAP_TYPE_READBACK;
    heap.CreationNodeMask = 1;
    heap.VisibleNodeMask = 1;
    D3D12_RESOURCE_DESC bufferDesc{};
    bufferDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    bufferDesc.Width = required;
    bufferDesc.Height = 1;
    bufferDesc.DepthOrArraySize = 1;
    bufferDesc.MipLevels = 1;
    bufferDesc.Format = DXGI_FORMAT_UNKNOWN;
    bufferDesc.SampleDesc.Count = 1;
    bufferDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    ComPtr<ID3D12Resource> readback;
    CtResult r = hrCheck(dev->device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE,
        &bufferDesc, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_ID3D12Resource,
        reinterpret_cast<void**>(readback.addressOf())), "CreateCommittedResource (readback)");
    if (r != CT_OK) return r;

    r = hrCheck(dev->uploadAllocator->Reset(), "Reset upload allocator (readback)");
    if (r != CT_OK) return r;
    r = hrCheck(dev->uploadList->Reset(dev->uploadAllocator.get(), nullptr), "Reset upload list (readback)");
    if (r != CT_OK) return r;
    D3D12_RESOURCE_BARRIER barrier{};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition.pResource = resource.get();
    barrier.Transition.StateBefore = state;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_SOURCE;
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    if (state != D3D12_RESOURCE_STATE_COPY_SOURCE) dev->uploadList->ResourceBarrier(1, &barrier);
    D3D12_TEXTURE_COPY_LOCATION src{};
    src.pResource = resource.get();
    src.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    src.SubresourceIndex = 0;
    D3D12_TEXTURE_COPY_LOCATION dst{};
    dst.pResource = readback.get();
    dst.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    dst.PlacedFootprint = footprint;
    dev->uploadList->CopyTextureRegion(&dst, 0, 0, 0, &src, nullptr);
    if (state != D3D12_RESOURCE_STATE_COPY_SOURCE) {
        barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_SOURCE;
        barrier.Transition.StateAfter = state;
        dev->uploadList->ResourceBarrier(1, &barrier);
    }
    r = hrCheck(dev->uploadList->Close(), "Close upload list (readback)");
    if (r != CT_OK) return r;
    ID3D12CommandList* lists[] = { dev->uploadList.get() };
    dev->queue->ExecuteCommandLists(1, lists);
    ++dev->uploadFenceValue;
    r = hrCheck(dev->queue->Signal(dev->uploadFence.get(), dev->uploadFenceValue), "Signal readback");
    if (r != CT_OK) return r;
    if (dev->uploadFence->GetCompletedValue() < dev->uploadFenceValue) {
        dev->uploadFence->SetEventOnCompletion(dev->uploadFenceValue, dev->uploadEvent);
        WaitForSingleObject(dev->uploadEvent, INFINITE);
    }
    void* mapped = nullptr;
    D3D12_RANGE readRange{ 0, static_cast<SIZE_T>(required) };
    r = hrCheck(readback->Map(0, &readRange, &mapped), "Map readback");
    if (r != CT_OK) return r;
    for (UINT y = 0; y < rows; ++y) {
        std::memcpy(static_cast<char*>(outPixels) + static_cast<size_t>(y) * texWidth * 4,
                    static_cast<const char*>(mapped) + static_cast<size_t>(y) * footprint.Footprint.RowPitch,
                    static_cast<size_t>(texWidth) * 4);
    }
    readback->Unmap(0, nullptr);
    return CT_OK;
}

// ---------------- D3D12Swapchain ----------------

CtResult D3D12Swapchain::init() {
    width = window->width();
    height = window->height();

    DXGI_SWAP_CHAIN_DESC1 desc{};
    desc.Width = width;
    desc.Height = height;
    desc.Format = format;
    desc.SampleDesc.Count = 1;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.BufferCount = 2;
    desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    desc.AlphaMode = DXGI_ALPHA_MODE_IGNORE;
    desc.Flags = 0;

    HWND hwnd = static_cast<HWND>(window->nativeHandle());
    if (!IsWindow(hwnd)) {
        setLastError("invalid HWND passed to D3D12 swapchain");
        return CT_ERR_PLATFORM;
    }

    ComPtr<IDXGISwapChain1> swapchain1;
    HRESULT hr = E_FAIL;
    const DXGI_SWAP_EFFECT effects[] = {
        DXGI_SWAP_EFFECT_FLIP_DISCARD,
        DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL,
        DXGI_SWAP_EFFECT_DISCARD
    };
    for (auto effect : effects) {
        desc.SwapEffect = effect;
        hr = dev->factory->CreateSwapChainForHwnd(dev->queue.get(),
            hwnd, &desc, nullptr, nullptr,
            swapchain1.addressOf());
        if (SUCCEEDED(hr)) break;
    }
    CtResult r = hrCheck(hr, "CreateSwapChainForHwnd");
    if (r != CT_OK) { dumpDxgiMessages(); return r; }

    r = hrCheck(swapchain1->QueryInterface(IID_IDXGISwapChain3,
        reinterpret_cast<void**>(swapchain.addressOf())), "QueryInterface(IDXGISwapChain3)");
    if (r != CT_OK) return r;

    D3D12_DESCRIPTOR_HEAP_DESC hd{};
    hd.NumDescriptors = 2;
    hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    hd.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
    r = hrCheck(dev->device->CreateDescriptorHeap(&hd, IID_ID3D12DescriptorHeap,
        reinterpret_cast<void**>(rtvHeap.addressOf())), "CreateDescriptorHeap");
    if (r != CT_OK) return r;
    rtvDescriptorSize = dev->device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

    backBuffers.resize(2);
    for (uint32_t i = 0; i < 2; ++i) {
        r = hrCheck(swapchain->GetBuffer(i, IID_ID3D12Resource,
            reinterpret_cast<void**>(backBuffers[i].addressOf())), "GetBuffer");
        if (r != CT_OK) return r;
        dev->device->CreateRenderTargetView(backBuffers[i].get(), nullptr, rtvAt(rtvHeap.get(), i, rtvDescriptorSize));
    }

    allocators.resize(2);
    for (uint32_t i = 0; i < 2; ++i) {
        r = hrCheck(dev->device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,
            IID_ID3D12CommandAllocator, reinterpret_cast<void**>(&allocators[i])), "CreateCommandAllocator");
        if (r != CT_OK) return r;
    }

    r = hrCheck(dev->device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT,
        allocators[0], nullptr, IID_ID3D12GraphicsCommandList,
        reinterpret_cast<void**>(commandList.addressOf())), "CreateCommandList");
    if (r != CT_OK) return r;
    commandList->Close();

    r = hrCheck(dev->device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_ID3D12Fence,
        reinterpret_cast<void**>(fence.addressOf())), "CreateFence");
    if (r != CT_OK) return r;
    fenceEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (!fenceEvent) { setLastError("CreateEventW failed"); return CT_ERR_PLATFORM; }
    return CT_OK;
}

D3D12Swapchain::~D3D12Swapchain() {
    if (fence && fenceEvent && fenceValue > 0) {
        fence->SetEventOnCompletion(fenceValue, fenceEvent);
        WaitForSingleObject(fenceEvent, INFINITE);
    }
    if (fenceEvent) CloseHandle(fenceEvent);
    if (vertexMapped && vertexBuffer) vertexBuffer->Unmap(0, nullptr);
    for (auto* a : allocators) if (a) a->Release();
}

CtResult D3D12Swapchain::beginFrame() {
    vertexOffset = 0;
    if (fence->GetCompletedValue() < fenceValue) {
        fence->SetEventOnCompletion(fenceValue, fenceEvent);
        WaitForSingleObject(fenceEvent, INFINITE);
    }
    uint32_t index = swapchain->GetCurrentBackBufferIndex();
    CtResult r = hrCheck(allocators[index]->Reset(), "CommandAllocator::Reset");
    if (r != CT_OK) return r;
    r = hrCheck(commandList->Reset(allocators[index], nullptr), "CommandList::Reset");
    if (r != CT_OK) return r;
    recording = true;
    return CT_OK;
}

CtResult D3D12Swapchain::beginPass(float r, float g, float b, float a) {
    if (!recording) return CT_ERR_BACKEND;
    uint32_t index = swapchain->GetCurrentBackBufferIndex();

    D3D12_RESOURCE_BARRIER barrier{};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition.pResource = backBuffers[index].get();
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    commandList->ResourceBarrier(1, &barrier);

    D3D12_CPU_DESCRIPTOR_HANDLE rtv = rtvAt(rtvHeap.get(), index, rtvDescriptorSize);
    commandList->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
    clearColor[0] = r; clearColor[1] = g; clearColor[2] = b; clearColor[3] = a;
    commandList->ClearRenderTargetView(rtv, clearColor, 0, nullptr);

    D3D12_VIEWPORT vp{ 0.f, 0.f, static_cast<float>(width), static_cast<float>(height), 0.f, 1.f };
    D3D12_RECT sc{ 0, 0, static_cast<LONG>(width), static_cast<LONG>(height) };
    commandList->RSSetViewports(1, &vp);
    commandList->RSSetScissorRects(1, &sc);
    currentPipeline = nullptr;
    return CT_OK;
}

void D3D12Swapchain::bindPipeline(IPipeline* pipeline) {
    currentPipeline = static_cast<D3D12Pipeline*>(pipeline);
    if (currentPipeline) {
        commandList->SetGraphicsRootSignature(currentPipeline->rootSignature.get());
        commandList->SetPipelineState(currentPipeline->pipelineState.get());
    }
}

void D3D12Swapchain::bindTexture(ITexture* texture) {
    if (!commandList) return;
    ID3D12DescriptorHeap* heap = nullptr;
    D3D12_GPU_DESCRIPTOR_HANDLE gpu{};
    if (auto* tex = dynamic_cast<D3D12Texture*>(texture)) {
        heap = tex->srvHeap.get(); gpu = tex->srvHeap->GetGPUDescriptorHandleForHeapStart();
    } else if (auto* target = dynamic_cast<D3D12RenderTarget*>(texture)) {
        heap = target->srvHeap.get(); gpu = target->srvHeap->GetGPUDescriptorHandleForHeapStart();
    }
    if (!heap) return;
    ID3D12DescriptorHeap* heaps[] = { heap };
    commandList->SetDescriptorHeaps(1, heaps);
    commandList->SetGraphicsRootDescriptorTable(0, gpu);
}

void D3D12Swapchain::setScissor(bool enable, float x, float y, float w, float h) {
    D3D12_RECT rect{};
    if (enable) {
        rect.left = static_cast<LONG>(x);
        rect.top = static_cast<LONG>(y);
        rect.right = static_cast<LONG>(x + w);
        rect.bottom = static_cast<LONG>(y + h);
    } else {
        rect.right = static_cast<LONG>(width);
        rect.bottom = static_cast<LONG>(height);
    }
    if (commandList) commandList->RSSetScissorRects(1, &rect);
}

void D3D12Swapchain::draw(uint32_t vertexCount, uint32_t instanceCount) {
    if (!currentPipeline) return;
    commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    commandList->DrawInstanced(vertexCount, instanceCount, 0, 0);
}

CtResult D3D12Swapchain::drawVertices(const void* data, size_t size, uint32_t count) {
    if (!data || count == 0) return CT_OK;
    const size_t alignedOffset = (vertexOffset + 255u) & ~size_t(255u);
    if (alignedOffset + size > vertexCapacity) {
        const size_t newCapacity = std::max(vertexCapacity * 2, alignedOffset + size);
        D3D12_HEAP_PROPERTIES heap{};
        heap.Type = D3D12_HEAP_TYPE_UPLOAD;
        heap.CreationNodeMask = 1;
        heap.VisibleNodeMask = 1;
        D3D12_RESOURCE_DESC desc{};
        desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        desc.Width = static_cast<UINT64>(newCapacity);
        desc.Height = 1;
        desc.DepthOrArraySize = 1;
        desc.MipLevels = 1;
        desc.Format = DXGI_FORMAT_UNKNOWN;
        desc.SampleDesc.Count = 1;
        desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        CtResult r = hrCheck(dev->device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE,
            &desc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_ID3D12Resource,
            reinterpret_cast<void**>(vertexBuffer.addressOf())), "CreateCommittedResource (vertex)");
        if (r != CT_OK) return r;
        D3D12_RANGE range{ 0, 0 };
        r = hrCheck(vertexBuffer->Map(0, &range, &vertexMapped), "Map vertex buffer");
        if (r != CT_OK) return r;
        vertexCapacity = newCapacity;
    }
    std::memcpy(static_cast<char*>(vertexMapped) + alignedOffset, data, size);

    D3D12_VERTEX_BUFFER_VIEW view{};
    view.BufferLocation = vertexBuffer->GetGPUVirtualAddress() + alignedOffset;
    view.SizeInBytes = static_cast<UINT>(size);
    view.StrideInBytes = sizeof(CtVertex);
    commandList->IASetVertexBuffers(0, 1, &view);
    commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    commandList->DrawInstanced(count, 1, 0, 0);
    vertexOffset = alignedOffset + size;
    return CT_OK;
}

void D3D12Swapchain::endPass() {
    if (!recording) return;
    uint32_t index = swapchain->GetCurrentBackBufferIndex();
    D3D12_RESOURCE_BARRIER barrier{};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition.pResource = backBuffers[index].get();
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    commandList->ResourceBarrier(1, &barrier);
    commandList->Close();
    recording = false;
}

CtResult D3D12Swapchain::present(bool vsync) {
    ID3D12CommandList* lists[] = { commandList.get() };
    dev->queue->ExecuteCommandLists(1, lists);
    HRESULT hr = swapchain->Present(vsync ? 1 : 0, 0);
    CtResult r = hrCheck(hr, "Present");
    if (r != CT_OK) return r;
    ++fenceValue;
    return hrCheck(dev->queue->Signal(fence.get(), fenceValue), "Signal");
}

void D3D12Swapchain::getSize(uint32_t& w, uint32_t& h) const { w = width; h = height; }

CtResult createD3D12Device(IDevice** out) {
    if (!out) return CT_ERR_INVALID_ARGUMENT;
    auto* dev = new D3D12Device();
    CtResult r = dev->init();
    if (r != CT_OK) { delete dev; return r; }
    *out = dev;
    return CT_OK;
}

} // namespace cetus::d3d12

#endif // _WIN32
