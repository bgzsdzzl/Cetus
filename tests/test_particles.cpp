#undef NDEBUG
#include <cetus/particles.h>
#include <cassert>
#include <cmath>
#include <cstdio>

int main() {
    CtParticleSystem ps = ct_particles_create(64);
    assert(ps != nullptr);
    assert(ct_particles_capacity(ps) == 64);
    assert(ct_particles_count(ps) == 0);

    ct_particles_set_position(ps, 0.f, 0.f);
    ct_particles_set_emit_rate(ps, 0.f);   // manual bursts only
    ct_particles_set_emitting(ps, 1);
    ct_particles_set_lifetime(ps, 1.0f, 1.0f);
    ct_particles_set_speed(ps, 0.2f, 0.2f);
    ct_particles_set_gravity(ps, 0.f, 0.f);
    ct_particles_set_drag(ps, 0.f);
    ct_particles_set_spread(ps, 3.14159265f);
    ct_particles_set_size(ps, 0.05f, 0.01f);
    ct_particles_set_color(ps, 1.f, 1.f, 1.f, 1.f);
    ct_particles_set_color_end(ps, 1.f, 0.f, 0.f, 0.f);

    // burst
    ct_particles_emit(ps, 10);
    assert(ct_particles_count(ps) == 10);

    // advance half life; still alive; no new emit (rate 0)
    ct_particles_update(ps, 0.5f);
    assert(ct_particles_count(ps) == 10);

    // advance past lifetime -> dead removed
    ct_particles_update(ps, 1.0f);
    assert(ct_particles_count(ps) == 0);

    // gravity affects velocity (not crash); emission rate
    ct_particles_set_gravity(ps, 0.f, 1.0f);
    ct_particles_set_emit_rate(ps, 100.f);
    ct_particles_update(ps, 0.1f);
    assert(ct_particles_count(ps) > 0);

    // capacity never exceeded
    for (int i = 0; i < 100; ++i) { ct_particles_emit(ps, 10); ct_particles_update(ps, 0.001f); }
    assert(ct_particles_count(ps) <= ct_particles_capacity(ps));

    // clear
    ct_particles_clear(ps);
    assert(ct_particles_count(ps) == 0);

    // render is safe (no active render context -> just builds; nulls noop)
    ct_particles_render(ps, nullptr, nullptr, 800.f, 600.f);
    ct_particles_render_target(ps, nullptr, nullptr, 800.f, 600.f);

    // shapes
    ct_particles_set_shape(ps, CT_PARTICLE_CIRCLE);
    ct_particles_emit(ps, 3);
    ct_particles_set_shape(ps, CT_PARTICLE_QUAD);

    // null safety
    ct_particles_set_position(nullptr, 0, 0);
    ct_particles_update(nullptr, 1.f);
    ct_particles_emit(nullptr, 5);
    ct_particles_clear(nullptr);
    assert(ct_particles_count(nullptr) == 0);
    assert(ct_particles_capacity(nullptr) == 0);
    ct_particles_destroy(nullptr);

    ct_particles_destroy(ps);
    std::printf("test_particles OK\n");
    return 0;
}
