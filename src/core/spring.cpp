/* Cetus CtSpring. C++20, exception-safe across C ABI. */
#include "cetus/spring.h"

#include <cmath>
#include <new>

struct CtSpringImpl {
    float value = 0.f, target = 0.f, velocity = 0.f;
    float stiffness = 170.f, damping = 26.f, mass = 1.f; // spring-ish defaults
};

extern "C" {

CtSpring ct_spring_create(float value) noexcept {
    CtSpringImpl* s = new (std::nothrow) CtSpringImpl();
    if (s) { s->value = value; s->target = value; }
    return s;
}
void ct_spring_destroy(CtSpring s) noexcept { delete s; }
void ct_spring_set_target(CtSpring s, float target) noexcept { if (s) s->target = target; }
void ct_spring_set_value(CtSpring s, float value) noexcept { if (s) { s->value = value; s->velocity = 0.f; } }
void ct_spring_set_params(CtSpring s, float stiffness, float damping, float mass) noexcept {
    if (!s) return; s->stiffness = stiffness; s->damping = damping; s->mass = mass > 1e-6f ? mass : 1.f;
}
void ct_spring_set_velocity(CtSpring s, float velocity) noexcept { if (s) s->velocity = velocity; }
float ct_spring_value(CtSpring s) noexcept { return s ? s->value : 0.f; }
float ct_spring_target(CtSpring s) noexcept { return s ? s->target : 0.f; }
float ct_spring_velocity(CtSpring s) noexcept { return s ? s->velocity : 0.f; }

float ct_spring_update(CtSpring s, float dtSeconds) noexcept {
    if (!s || dtSeconds <= 0.f) return s ? s->value : 0.f;
    // semi-implicit Euler with fixed substeps for stability
    const float h = 1.f / 240.f;
    int steps = (int)std::ceil(dtSeconds / h); if (steps < 1) steps = 1; if (steps > 4096) steps = 4096;
    const float dt = dtSeconds / (float)steps;
    for (int i = 0; i < steps; ++i) {
        const float displacement = s->value - s->target;
        const float springForce = -s->stiffness * displacement;
        const float dampingForce = -s->damping * s->velocity;
        const float accel = (springForce + dampingForce) / s->mass;
        s->velocity += accel * dt;
        s->value += s->velocity * dt;
        if (!std::isfinite(s->value) || !std::isfinite(s->velocity)) { s->value = s->target; s->velocity = 0.f; break; }
    }
    return s->value;
}

int ct_spring_at_rest(CtSpring s, float valueEps, float velEps) noexcept {
    if (!s) return 1;
    return std::fabs(s->value - s->target) <= valueEps && std::fabs(s->velocity) <= velEps ? 1 : 0;
}

} /* extern "C" */
