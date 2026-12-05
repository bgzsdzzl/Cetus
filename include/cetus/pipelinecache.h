/* Original Cetus pipeline cache. */
#ifndef CETUS_PIPELINECACHE_H_INCLUDED
#define CETUS_PIPELINECACHE_H_INCLUDED

#include "cetus/cetus.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct CtPipelineCacheImpl* CtPipelineCache;

CT_API CtPipelineCache ct_pipeline_cache_create(void);
CT_API void ct_pipeline_cache_destroy(CtPipelineCache cache);
CT_API CtResult ct_pipeline_cache_get(CtPipelineCache cache, CtDevice device,
                                      CtSwapchain swapchain, CtShader shader,
                                      CtPipeline* out_pipeline);
CT_API CtResult ct_pipeline_cache_get_target(CtPipelineCache cache, CtDevice device,
                                             CtRenderTarget target, CtShader shader,
                                             int use3D, int depthTest,
                                             CtPipeline* out_pipeline);
CT_API void ct_pipeline_cache_clear(CtPipelineCache cache);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CETUS_PIPELINECACHE_H_INCLUDED */
