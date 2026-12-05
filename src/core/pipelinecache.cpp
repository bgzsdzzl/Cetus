#include "cetus/pipelinecache.h"
#include <sstream>
#include <string>
#include <unordered_map>

struct CtPipelineCacheImpl {
    std::unordered_map<std::string, CtPipeline> entries;
};

static std::string makeKey(void* device, void* target, void* shader, int use3D, int depthTest) {
    std::ostringstream out;
    out << reinterpret_cast<uintptr_t>(device) << ':'
        << reinterpret_cast<uintptr_t>(target) << ':'
        << reinterpret_cast<uintptr_t>(shader) << ':'
        << use3D << ':' << depthTest;
    return out.str();
}

extern "C" {

CtPipelineCache ct_pipeline_cache_create(void) { return new CtPipelineCacheImpl(); }

void ct_pipeline_cache_destroy(CtPipelineCache cache) {
    if (!cache) return;
    ct_pipeline_cache_clear(cache);
    delete cache;
}

CtResult ct_pipeline_cache_get(CtPipelineCache cache, CtDevice device,
                               CtSwapchain swapchain, CtShader shader,
                               CtPipeline* out_pipeline) {
    if (!cache || !out_pipeline) return CT_ERR_INVALID_ARGUMENT;
    const std::string key = makeKey(device, swapchain, shader, 0, 0);
    auto it = cache->entries.find(key);
    if (it != cache->entries.end()) { *out_pipeline = it->second; return CT_OK; }
    CtPipeline pipeline = nullptr;
    CtResult r = ct_pipeline_create(device, swapchain, shader, &pipeline);
    if (r != CT_OK) return r;
    cache->entries.emplace(key, pipeline);
    *out_pipeline = pipeline;
    return CT_OK;
}

CtResult ct_pipeline_cache_get_target(CtPipelineCache cache, CtDevice device,
                                      CtRenderTarget target, CtShader shader,
                                      int use3D, int depthTest,
                                      CtPipeline* out_pipeline) {
    if (!cache || !out_pipeline) return CT_ERR_INVALID_ARGUMENT;
    const std::string key = makeKey(device, target, shader, use3D, depthTest);
    auto it = cache->entries.find(key);
    if (it != cache->entries.end()) { *out_pipeline = it->second; return CT_OK; }
    CtPipeline pipeline = nullptr;
    CtResult r = ct_pipeline_create_for_target(device, target, shader, use3D, depthTest, &pipeline);
    if (r != CT_OK) return r;
    cache->entries.emplace(key, pipeline);
    *out_pipeline = pipeline;
    return CT_OK;
}

void ct_pipeline_cache_clear(CtPipelineCache cache) {
    if (!cache) return;
    for (auto& [key, pipeline] : cache->entries) ct_pipeline_destroy(pipeline);
    cache->entries.clear();
}

} // extern "C"
