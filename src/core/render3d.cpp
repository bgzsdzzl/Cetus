#include "cetus/render3d.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

namespace {

using Mat4 = float[16];

void identity(Mat4 m) {
    std::memset(m, 0, sizeof(Mat4));
    m[0] = m[5] = m[10] = m[15] = 1.0f;
}

void multiply(Mat4 out, const Mat4 a, const Mat4 b) {
    Mat4 temp{};
    for (int c = 0; c < 4; ++c) {
        for (int r = 0; r < 4; ++r) {
            float sum = 0.0f;
            for (int k = 0; k < 4; ++k) sum += a[k * 4 + r] * b[c * 4 + k];
            temp[c * 4 + r] = sum;
        }
    }
    std::memcpy(out, temp, sizeof(Mat4));
}

void perspective(Mat4 m, float fovY, float aspect, float nearZ, float farZ) {
    std::memset(m, 0, sizeof(Mat4));
    if (aspect <= 0.0f || nearZ <= 0.0f || farZ <= nearZ) { identity(m); return; }
    const float f = 1.0f / std::tan(fovY * 0.5f);
    m[0] = f / aspect;
    m[5] = f;
    m[10] = farZ / (nearZ - farZ);
    m[11] = -1.0f;
    m[14] = (farZ * nearZ) / (nearZ - farZ);
}

void normalize(float& x, float& y, float& z) {
    const float length = std::sqrt(x * x + y * y + z * z);
    if (length > 0.000001f) { x /= length; y /= length; z /= length; }
}

void lookAt(Mat4 m, float ex, float ey, float ez,
            float tx, float ty, float tz,
            float ux, float uy, float uz) {
    float zx = ex - tx, zy = ey - ty, zz = ez - tz;
    normalize(zx, zy, zz);
    float xx = uy * zz - uz * zy;
    float xy = uz * zx - ux * zz;
    float xz = ux * zy - uy * zx;
    normalize(xx, xy, xz);
    const float yx = zy * xz - zz * xy;
    const float yy = zz * xx - zx * xz;
    const float yz = zx * xy - zy * xx;
    identity(m);
    m[0] = xx; m[4] = xy; m[8] = xz;
    m[1] = yx; m[5] = yy; m[9] = yz;
    m[2] = zx; m[6] = zy; m[10] = zz;
    m[12] = -(xx * ex + xy * ey + xz * ez);
    m[13] = -(yx * ex + yy * ey + yz * ez);
    m[14] = -(zx * ex + zy * ey + zz * ez);
}

void project(const Mat4 m, float x, float y, float z,
             float& outX, float& outY, float& outZ, float& outW) {
    outX = m[0] * x + m[4] * y + m[8] * z + m[12];
    outY = m[1] * x + m[5] * y + m[9] * z + m[13];
    outZ = m[2] * x + m[6] * y + m[10] * z + m[14];
    outW = m[3] * x + m[7] * y + m[11] * z + m[15];
}

} // namespace

struct CtCameraImpl {
    Mat4 view{};
    Mat4 projection{};
    Mat4 viewProjection{};
    CtCameraImpl() { identity(view); identity(projection); identity(viewProjection); }
};

struct CtMeshImpl {
    std::vector<CtVertex3D> vertices;
    std::vector<uint32_t> indices;
};

extern "C" {

CtCamera ct_camera_create(void) {
    return new CtCameraImpl();
}

void ct_camera_destroy(CtCamera camera) {
    delete camera;
}

void ct_camera_set_perspective(CtCamera camera, float fovY, float aspect, float nearZ, float farZ) {
    if (!camera) return;
    perspective(camera->projection, fovY, aspect, nearZ, farZ);
    multiply(camera->viewProjection, camera->projection, camera->view);
}

void ct_camera_look_at(CtCamera camera, float eyeX, float eyeY, float eyeZ,
                       float targetX, float targetY, float targetZ,
                       float upX, float upY, float upZ) {
    if (!camera) return;
    lookAt(camera->view, eyeX, eyeY, eyeZ, targetX, targetY, targetZ, upX, upY, upZ);
    multiply(camera->viewProjection, camera->projection, camera->view);
}

CtMesh ct_mesh_create(void) {
    return new CtMeshImpl();
}

void ct_mesh_destroy(CtMesh mesh) {
    delete mesh;
}

CtResult ct_mesh_set_vertices(CtMesh mesh, const CtVertex3D* vertices, uint32_t count) {
    if (!mesh || !vertices) return CT_ERR_INVALID_ARGUMENT;
    mesh->vertices.assign(vertices, vertices + count);
    return CT_OK;
}

uint32_t ct_mesh_vertex_count(CtMesh mesh) {
    return mesh ? static_cast<uint32_t>(mesh->vertices.size()) : 0;
}

CtResult ct_mesh_set_indices(CtMesh mesh, const uint32_t* indices, uint32_t count) {
    if (!mesh || (!indices && count != 0)) return CT_ERR_INVALID_ARGUMENT;
    if (indices) mesh->indices.assign(indices, indices + count);
    else mesh->indices.clear();
    return CT_OK;
}

uint32_t ct_mesh_index_count(CtMesh mesh) {
    return mesh ? static_cast<uint32_t>(mesh->indices.size()) : 0;
}

CtResult ct_mesh_draw(CtMesh mesh, CtSwapchain swapchain, CtPipeline pipeline, CtCamera camera) {
    if (!mesh || !swapchain || !pipeline || !camera || mesh->vertices.empty()) return CT_ERR_INVALID_ARGUMENT;
    std::vector<CtVertex> screen;
    screen.reserve(mesh->vertices.size());
    for (const auto& v : mesh->vertices) {
        float x = 0.0f, y = 0.0f, z = 0.0f, w = 1.0f;
        project(camera->viewProjection, v.x, v.y, v.z, x, y, z, w);
        if (w <= 0.000001f) continue;
        screen.push_back({ x / w, y / w, v.r, v.g, v.b, v.a, v.u, v.v });
    }
    if (screen.empty()) return CT_OK;
    ct_bind_pipeline(swapchain, pipeline);
    return ct_draw_vertices(swapchain, pipeline, screen.data(), static_cast<uint32_t>(screen.size()));
}

CtResult ct_mesh_draw_indexed(CtMesh mesh, CtRenderTarget target, CtPipeline pipeline, CtCamera camera) {
    if (!mesh || !target || !pipeline || !camera || mesh->vertices.empty() || mesh->indices.empty())
        return CT_ERR_INVALID_ARGUMENT;
    std::vector<CtVertex3D> screen;
    screen.reserve(mesh->indices.size());
    for (uint32_t index : mesh->indices) {
        if (index >= mesh->vertices.size()) return CT_ERR_INVALID_ARGUMENT;
        const auto& v = mesh->vertices[index];
        float x = 0.0f, y = 0.0f, z = 0.0f, w = 1.0f;
        project(camera->viewProjection, v.x, v.y, v.z, x, y, z, w);
        if (w <= 0.000001f) continue;
        screen.push_back({ x / w, y / w, z / w, v.r, v.g, v.b, v.a, v.u, v.v });
    }
    if (screen.empty()) return CT_OK;
    return ct_render_target_draw_vertices3d(target, pipeline, screen.data(), static_cast<uint32_t>(screen.size()));
}

} // extern "C"
