/* Cetus CtParticleSystem. C++20, exception-safe across the C ABI. */
#include "cetus/particles.h"
#include "core/cetus_internal.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <new>
#include <random>
#include <vector>

namespace {

constexpr float kTwoPi = 6.28318530717958647692f;

struct Particle {
    float x = 0.f, y = 0.f;
    float vx = 0.f, vy = 0.f;
    float life = 0.f, maxLife = 1.f;
    float size0 = 0.02f, size1 = 0.0f;
    float r0 = 1, g0 = 1, b0 = 1, a0 = 1;
    float r1 = 1, g1 = 1, b1 = 1, a1 = 0;
    float rot = 0.f, rotVel = 0.f;
};

CtVertex makeV(float x, float y, float r, float g, float b, float a) {
    return CtVertex{ x, y, r, g, b, a, 0.f, 0.f };
}

} // namespace

struct CtParticleSystemImpl {
    std::vector<Particle> particles;
    uint32_t maxParticles = 1024;
    // emitter
    float ex = 0.f, ey = 0.f;
    float emitRate = 50.f;
    float lifeMin = 0.5f, lifeMax = 1.5f;
    float speedMin = 0.1f, speedMax = 0.5f;
    float spread = kTwoPi;      // half-angle; PI=omni
    float direction = 0.f;
    float gx = 0.f, gy = 0.f;
    float drag = 0.f;
    float size0 = 0.03f, size1 = 0.0f;
    float r0 = 1, g0 = 1, b0 = 1, a0 = 1;
    float r1 = 1, g1 = 1, b1 = 1, a1 = 0;
    CtParticleShape shape = CT_PARTICLE_QUAD;
    bool emitting = true;
    float emitAccum = 0.f;
    std::mt19937 rng{ 0xC0FFEEu };

    float frand(float a, float b) {
        if (b <= a) return a;
        std::uniform_real_distribution<float> d(a, b);
        return d(rng);
    }

    void spawnOne() {
        if (particles.size() >= maxParticles) {
            // recycle oldest
            if (particles.empty()) return;
            particles.erase(particles.begin());
        }
        Particle p;
        p.x = ex; p.y = ey;
        const float ang = direction + frand(-spread, spread);
        const float spd = frand(speedMin, speedMax);
        p.vx = std::cos(ang) * spd;
        p.vy = std::sin(ang) * spd;
        p.maxLife = frand(lifeMin, lifeMax);
        p.life = p.maxLife;
        p.size0 = size0; p.size1 = size1;
        p.r0 = r0; p.g0 = g0; p.b0 = b0; p.a0 = a0;
        p.r1 = r1; p.g1 = g1; p.b1 = b1; p.a1 = a1;
        p.rot = frand(0.f, kTwoPi);
        p.rotVel = frand(-3.f, 3.f);
        particles.push_back(p);
    }
};

namespace {

void renderInto(std::vector<CtVertex>& out, const CtParticleSystemImpl& ps,
                float viewW, float viewH) {
    out.clear();
    out.reserve(ps.particles.size() * 6);
    (void)viewW; (void)viewH; // particles + size are in NDC
    for (const Particle& p : ps.particles) {
        const float t = p.maxLife > 0.f ? (1.0f - p.life / p.maxLife) : 1.0f; // 0..1 age
        const float size = p.size0 + (p.size1 - p.size0) * t;
        const float r = p.r0 + (p.r1 - p.r0) * t;
        const float g = p.g0 + (p.g1 - p.g0) * t;
        const float b = p.b0 + (p.b1 - p.b0) * t;
        const float a = p.a0 + (p.a1 - p.a0) * t;
        if (a <= 0.001f || size <= 0.0001f) continue;
        const float halfN = size * 0.5f; // size is NDC
        const float x0 = p.x - halfN, x1 = p.x + halfN;
        const float y0 = p.y - halfN, y1 = p.y + halfN;
        if (ps.shape == CT_PARTICLE_CIRCLE) {
            constexpr int kSeg = 8; // shaped circle fan
            const float rad = halfN;
            for (int i = 1; i <= kSeg; ++i) {
                const float a0 = kTwoPi * (float)(i - 1) / kSeg;
                const float a1 = kTwoPi * (float)i / kSeg;
                out.push_back(makeV(p.x, p.y, r, g, b, a));
                out.push_back(makeV(p.x + std::cos(a0) * rad, p.y + std::sin(a0) * rad, r, g, b, a));
                out.push_back(makeV(p.x + std::cos(a1) * rad, p.y + std::sin(a1) * rad, r, g, b, a));
            }
        } else {
            out.push_back(makeV(x0, y0, r, g, b, a)); out.push_back(makeV(x1, y0, r, g, b, a)); out.push_back(makeV(x1, y1, r, g, b, a));
            out.push_back(makeV(x0, y0, r, g, b, a)); out.push_back(makeV(x1, y1, r, g, b, a)); out.push_back(makeV(x0, y1, r, g, b, a));
        }
    }
}

} // namespace

extern "C" {

CtParticleSystem ct_particles_create(uint32_t maxParticles) noexcept {
    CtParticleSystemImpl* ps = new (std::nothrow) CtParticleSystemImpl();
    if (!ps) return nullptr;
    try {
        ps->maxParticles = maxParticles ? maxParticles : 1;
        ps->particles.reserve(ps->maxParticles);
    } catch (...) { delete ps; return nullptr; }
    return ps;
}

void ct_particles_destroy(CtParticleSystem ps) noexcept { delete ps; }

void ct_particles_set_position(CtParticleSystem ps, float x, float y) noexcept { if (ps) { ps->ex = x; ps->ey = y; } }
void ct_particles_set_emit_rate(CtParticleSystem ps, float perSecond) noexcept { if (ps) ps->emitRate = perSecond; }
void ct_particles_set_lifetime(CtParticleSystem ps, float minS, float maxS) noexcept { if (ps) { ps->lifeMin = minS; ps->lifeMax = maxS < minS ? minS : maxS; } }
void ct_particles_set_speed(CtParticleSystem ps, float minS, float maxS) noexcept { if (ps) { ps->speedMin = minS; ps->speedMax = maxS < minS ? minS : maxS; } }
void ct_particles_set_spread(CtParticleSystem ps, float halfAngle) noexcept { if (ps) ps->spread = halfAngle; }
void ct_particles_set_direction(CtParticleSystem ps, float radians) noexcept { if (ps) ps->direction = radians; }
void ct_particles_set_gravity(CtParticleSystem ps, float gx, float gy) noexcept { if (ps) { ps->gx = gx; ps->gy = gy; } }
void ct_particles_set_drag(CtParticleSystem ps, float dragPerSecond) noexcept { if (ps) ps->drag = dragPerSecond; }
void ct_particles_set_size(CtParticleSystem ps, float startSize, float endSize) noexcept { if (ps) { ps->size0 = startSize; ps->size1 = endSize; } }
void ct_particles_set_color(CtParticleSystem ps, float r, float g, float b, float a) noexcept { if (ps) { ps->r0 = r; ps->g0 = g; ps->b0 = b; ps->a0 = a; } }
void ct_particles_set_color_end(CtParticleSystem ps, float r, float g, float b, float a) noexcept { if (ps) { ps->r1 = r; ps->g1 = g; ps->b1 = b; ps->a1 = a; } }
void ct_particles_set_shape(CtParticleSystem ps, CtParticleShape shape) noexcept { if (ps) ps->shape = shape; }
void ct_particles_set_emitting(CtParticleSystem ps, int emitting) noexcept { if (ps) ps->emitting = emitting != 0; }

void ct_particles_update(CtParticleSystem ps, float dtSeconds) noexcept {
    if (!ps || dtSeconds <= 0.f) return;
    try {
        // integrate + age
        for (Particle& p : ps->particles) {
            p.life -= dtSeconds;
            // acceleration + drag
            p.vx += ps->gx * dtSeconds;
            p.vy += ps->gy * dtSeconds;
            if (ps->drag > 0.f) {
                const float k = std::max(0.0f, 1.0f - ps->drag * dtSeconds);
                p.vx *= k; p.vy *= k;
            }
            p.x += p.vx * dtSeconds;
            p.y += p.vy * dtSeconds;
            p.rot += p.rotVel * dtSeconds;
        }
        // remove dead
        ps->particles.erase(std::remove_if(ps->particles.begin(), ps->particles.end(),
            [](const Particle& p) { return p.life <= 0.f; }), ps->particles.end());
        // emit
        if (ps->emitting && ps->emitRate > 0.f) {
            ps->emitAccum += ps->emitRate * dtSeconds;
            while (ps->emitAccum >= 1.0f) { ps->spawnOne(); ps->emitAccum -= 1.0f; }
        }
    } catch (...) {}
}

void ct_particles_emit(CtParticleSystem ps, uint32_t count) noexcept {
    if (!ps) return;
    try { for (uint32_t i = 0; i < count; ++i) ps->spawnOne(); } catch (...) {}
}

void ct_particles_render(CtParticleSystem ps, CtSwapchain swapchain, CtPipeline pipeline,
                         float viewWidth, float viewHeight) noexcept {
    if (!ps || !swapchain || !pipeline || viewWidth <= 0.f || viewHeight <= 0.f) return;
    try {
        std::vector<CtVertex> verts;
        renderInto(verts, *ps, viewWidth, viewHeight);
        if (!verts.empty()) ct_draw_vertices(swapchain, pipeline, verts.data(), (uint32_t)verts.size());
    } catch (...) {}
}

void ct_particles_render_target(CtParticleSystem ps, CtRenderTarget target, CtPipeline pipeline,
                                float viewWidth, float viewHeight) noexcept {
    if (!ps || !target || !pipeline || viewWidth <= 0.f || viewHeight <= 0.f) return;
    try {
        std::vector<CtVertex> verts;
        renderInto(verts, *ps, viewWidth, viewHeight);
        if (!verts.empty()) ct_render_target_draw_vertices(target, pipeline, verts.data(), (uint32_t)verts.size());
    } catch (...) {}
}

uint32_t ct_particles_count(CtParticleSystem ps) noexcept { return ps ? (uint32_t)ps->particles.size() : 0u; }
uint32_t ct_particles_capacity(CtParticleSystem ps) noexcept { return ps ? ps->maxParticles : 0u; }
void ct_particles_clear(CtParticleSystem ps) noexcept { if (ps) ps->particles.clear(); }

} /* extern "C" */
