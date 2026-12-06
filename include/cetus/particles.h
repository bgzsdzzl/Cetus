/* Cetus CtParticleSystem — real-time particle effects on top of Cetus RHI.
 *
 * Emitter + per-particle physics (velocity, acceleration/gravity, drag),
 * life, size (start->end), color (start->end + alpha fade), rotation; shape
 * quad or shaped circle (CtShape). Renders with `ct_draw_vertices`. C++20, C ABI.
 */
#ifndef CETUS_PARTICLES_H_INCLUDED
#define CETUS_PARTICLES_H_INCLUDED

#include "cetus/cetus.h"

#ifdef __cplusplus
extern "C" {
#define CT_NOEXCEPT noexcept
#else
#define CT_NOEXCEPT
#endif

typedef struct CtParticleSystemImpl* CtParticleSystem;

typedef enum CtParticleShape {
    CT_PARTICLE_QUAD = 0,
    CT_PARTICLE_CIRCLE = 1
} CtParticleShape;

CT_API CtParticleSystem ct_particles_create(uint32_t maxParticles) CT_NOEXCEPT;
CT_API void  ct_particles_destroy(CtParticleSystem ps) CT_NOEXCEPT;

/* emitter */
CT_API void  ct_particles_set_position(CtParticleSystem ps, float x, float y) CT_NOEXCEPT;
CT_API void  ct_particles_set_emit_rate(CtParticleSystem ps, float perSecond) CT_NOEXCEPT;
CT_API void  ct_particles_set_lifetime(CtParticleSystem ps, float minSeconds, float maxSeconds) CT_NOEXCEPT;
CT_API void  ct_particles_set_speed(CtParticleSystem ps, float minSpeed, float maxSpeed) CT_NOEXCEPT;
CT_API void  ct_particles_set_spread(CtParticleSystem ps, float halfAngleRadians) CT_NOEXCEPT; /* cone width; PI = omni */
CT_API void  ct_particles_set_direction(CtParticleSystem ps, float radians) CT_NOEXCEPT;
CT_API void  ct_particles_set_gravity(CtParticleSystem ps, float gx, float gy) CT_NOEXCEPT;
CT_API void  ct_particles_set_drag(CtParticleSystem ps, float dragPerSecond) CT_NOEXCEPT;
CT_API void  ct_particles_set_size(CtParticleSystem ps, float startSize, float endSize) CT_NOEXCEPT;
CT_API void  ct_particles_set_color(CtParticleSystem ps, float r, float g, float b, float a) CT_NOEXCEPT;       /* start */
CT_API void  ct_particles_set_color_end(CtParticleSystem ps, float r, float g, float b, float a) CT_NOEXCEPT;   /* end */
CT_API void  ct_particles_set_shape(CtParticleSystem ps, CtParticleShape shape) CT_NOEXCEPT;
CT_API void  ct_particles_set_emitting(CtParticleSystem ps, int emitting) CT_NOEXCEPT;

/* advance + emit; dtSeconds */
CT_API void  ct_particles_update(CtParticleSystem ps, float dtSeconds) CT_NOEXCEPT;
/* burst N immediately */
CT_API void  ct_particles_emit(CtParticleSystem ps, uint32_t count) CT_NOEXCEPT;
/* render into active render pass (NDC; viewW/viewH px to NDC). triangle shader. */
CT_API void  ct_particles_render(CtParticleSystem ps, CtSwapchain swapchain, CtPipeline pipeline,
                                 float viewWidth, float viewHeight) CT_NOEXCEPT;
CT_API void  ct_particles_render_target(CtParticleSystem ps, CtRenderTarget target, CtPipeline pipeline,
                                        float viewWidth, float viewHeight) CT_NOEXCEPT;

CT_API uint32_t ct_particles_count(CtParticleSystem ps) CT_NOEXCEPT;   /* live */
CT_API uint32_t ct_particles_capacity(CtParticleSystem ps) CT_NOEXCEPT;
CT_API void  ct_particles_clear(CtParticleSystem ps) CT_NOEXCEPT;

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CETUS_PARTICLES_H_INCLUDED */
