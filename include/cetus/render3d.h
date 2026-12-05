/* Minimal software transform helper for 3D data drawn through Cetus RHI. */
#ifndef CETUS_RENDER3D_H_INCLUDED
#define CETUS_RENDER3D_H_INCLUDED

#include "cetus/cetus.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct CtCameraImpl* CtCamera;
typedef struct CtMeshImpl* CtMesh;

typedef struct CtVertex3D {
    float x, y, z;
    float r, g, b, a;
    float u, v;
} CtVertex3D;

CT_API CtCamera ct_camera_create(void);
CT_API void ct_camera_destroy(CtCamera camera);
CT_API void ct_camera_set_perspective(CtCamera camera, float fovY, float aspect, float nearZ, float farZ);
CT_API void ct_camera_look_at(CtCamera camera, float eyeX, float eyeY, float eyeZ,
                              float targetX, float targetY, float targetZ,
                              float upX, float upY, float upZ);

CT_API CtMesh ct_mesh_create(void);
CT_API void ct_mesh_destroy(CtMesh mesh);
CT_API CtResult ct_mesh_set_vertices(CtMesh mesh, const CtVertex3D* vertices, uint32_t count);
CT_API uint32_t ct_mesh_vertex_count(CtMesh mesh);
CT_API CtResult ct_mesh_set_indices(CtMesh mesh, const uint32_t* indices, uint32_t count);
CT_API uint32_t ct_mesh_index_count(CtMesh mesh);
CT_API CtResult ct_mesh_draw(CtMesh mesh, CtSwapchain swapchain, CtPipeline pipeline, CtCamera camera);
CT_API CtResult ct_mesh_draw_indexed(CtMesh mesh, CtRenderTarget target, CtPipeline pipeline, CtCamera camera);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CETUS_RENDER3D_H_INCLUDED */
