#undef NDEBUG // keep assertions active even in Release; assertions perform calls
#include <cetus/animation.h>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <vector>

static std::vector<float> g_values;

static void collect(CtAnimation, float value, void*) { g_values.push_back(value); }

static bool near(float a, float b, float eps = 1e-3f) { return std::fabs(a - b) <= eps; }

int main() {
    // ---- easing curves ----
    assert(near(ct_easing_eval(CT_EASING_LINEAR, 0.0f), 0.0f));
    assert(near(ct_easing_eval(CT_EASING_LINEAR, 1.0f), 1.0f));
    assert(near(ct_easing_eval(CT_EASING_LINEAR, 0.5f), 0.5f));
    assert(near(ct_easing_eval(CT_EASING_EASE_IN_QUAD, 0.5f), 0.25f));
    assert(near(ct_easing_eval(CT_EASING_EASE_OUT_QUAD, 0.5f), 0.75f));
    assert(near(ct_easing_eval(CT_EASING_EASE_IN_OUT_QUAD, 0.5f), 0.5f));
    assert(near(ct_easing_eval(CT_EASING_EASE_IN_CUBIC, 0.5f), 0.125f));
    assert(near(ct_easing_eval(CT_EASING_EASE_OUT_CUBIC, 0.5f), 0.875f));
    // clamp out-of-range
    assert(near(ct_easing_eval(CT_EASING_LINEAR, -3.0f), 0.0f));
    assert(near(ct_easing_eval(CT_EASING_LINEAR, 5.0f), 1.0f));
    // endpoints for every easing
    for (int e = 0; e < CT_EASING_COUNT; ++e) {
        assert(near(ct_easing_eval(static_cast<CtEasing>(e), 0.0f), 0.0f, 1e-2f));
        assert(near(ct_easing_eval(static_cast<CtEasing>(e), 1.0f), 1.0f, 1e-2f));
    }

    // ---- null safety ----
    assert(ct_animation_tick(nullptr, 16) == 0);
    assert(ct_animation_is_running(nullptr) == 0);
    assert(near(ct_animation_value(nullptr), 0.0f));
    ct_animation_start(nullptr);
    ct_animation_stop(nullptr);
    ct_animation_reset(nullptr);
    ct_animation_destroy(nullptr);
    ct_animation_set_easing(nullptr, CT_EASING_LINEAR);

    // ---- basic tween ----
    g_values.clear();
    const uint32_t baseCount = ct_animation_count();
    CtAnimation a = ct_animation_create(0.0f, 100.0f, 100, CT_EASING_LINEAR, &collect, nullptr);
    assert(a != nullptr);
    assert(ct_animation_count() == baseCount + 1);
    assert(ct_animation_is_running(a) == 0);          // not started
    assert(near(ct_animation_value(a), 0.0f));

    ct_animation_start(a);
    assert(ct_animation_is_running(a) == 1);
    assert(!g_values.empty() && near(g_values.front(), 0.0f)); // first frame emitted

    assert(ct_animation_tick(a, 50) == 1);
    assert(near(ct_animation_value(a), 50.0f, 1.0f));
    assert(near(ct_animation_progress(a), 0.5f, 1e-2f));
    assert(ct_animation_elapsed(a) == 50);

    const int rc = ct_animation_tick(a, 50);           // reaches end
    assert(rc == 0);
    assert(ct_animation_is_running(a) == 0);
    assert(near(ct_animation_value(a), 100.0f, 1e-3f));
    assert(near(g_values.back(), 100.0f, 1e-3f));
    assert(ct_animation_tick(a, 16) == 0);             // inactive

    ct_animation_destroy(a);
    assert(ct_animation_count() == baseCount);

    // ---- eased tween uses curve ----
    CtAnimation e = ct_animation_create(0.0f, 1.0f, 100, CT_EASING_EASE_IN_QUAD, nullptr, nullptr);
    ct_animation_start(e);
    ct_animation_tick(e, 50);
    assert(near(ct_animation_value(e), 0.25f, 1e-2f)); // ease_in_quad(0.5)
    ct_animation_destroy(e);

    // ---- duration 0 snaps ----
    g_values.clear();
    CtAnimation z = ct_animation_create(3.0f, 9.0f, 0, CT_EASING_LINEAR, &collect, nullptr);
    ct_animation_start(z);
    assert(ct_animation_is_running(z) == 0);
    assert(near(ct_animation_value(z), 9.0f));
    assert(!g_values.empty() && near(g_values.back(), 9.0f));
    ct_animation_destroy(z);

    // ---- loop ----
    CtAnimation l = ct_animation_create(0.0f, 1.0f, 100, CT_EASING_LINEAR, nullptr, nullptr);
    ct_animation_set_loop(l, 1);
    ct_animation_start(l);
    assert(ct_animation_tick(l, 100) == 1);            // wrap, still running
    assert(ct_animation_is_running(l) == 1);
    assert(ct_animation_tick(l, 50) == 1);
    assert(near(ct_animation_progress(l), 0.5f, 1e-2f));
    ct_animation_destroy(l);

    // ---- pingpong ----
    CtAnimation p = ct_animation_create(0.0f, 1.0f, 100, CT_EASING_LINEAR, nullptr, nullptr);
    ct_animation_set_loop(p, 1);
    ct_animation_set_pingpong(p, 1);
    ct_animation_start(p);
    ct_animation_tick(p, 100);                          // end first cycle -> reversed
    // now reversed; at wrap elapsed=0 -> value should be `to` (1.0)
    assert(near(ct_animation_value(p), 1.0f, 1e-2f));
    ct_animation_tick(p, 50);                           // halfway back
    assert(near(ct_animation_value(p), 0.5f, 1e-2f));
    ct_animation_destroy(p);

    // ---- one tick crossing several cycles ----
    CtAnimation m = ct_animation_create(0.0f, 1.0f, 100, CT_EASING_LINEAR, nullptr, nullptr);
    ct_animation_set_loop(m, 1);
    ct_animation_start(m);
    // 3 full cycles + 50ms into 4th; pingpong OFF -> value 0.5
    assert(ct_animation_tick(m, 350) == 1);
    assert(near(ct_animation_value(m), 0.5f, 1e-2f));
    ct_animation_destroy(m);

    CtAnimation mp = ct_animation_create(0.0f, 1.0f, 100, CT_EASING_LINEAR, nullptr, nullptr);
    ct_animation_set_loop(mp, 1);
    ct_animation_set_pingpong(mp, 1);
    ct_animation_start(mp);
    // 2 full cycles + 50ms -> back to forward direction at 0.5 (parity even)
    assert(ct_animation_tick(mp, 250) == 1);
    assert(near(ct_animation_value(mp), 0.5f, 1e-2f));
    // next tick completes forward cycle -> reversed peak at 1.0
    assert(ct_animation_tick(mp, 50) == 1);
    assert(near(ct_animation_value(mp), 1.0f, 1e-2f));
    ct_animation_destroy(mp);

    // ---- stop / reset ----
    CtAnimation s = ct_animation_create(0.0f, 10.0f, 100, CT_EASING_LINEAR, nullptr, nullptr);
    ct_animation_start(s);
    ct_animation_tick(s, 40);
    ct_animation_stop(s);
    assert(ct_animation_is_running(s) == 0);
    const float held = ct_animation_value(s);
    ct_animation_tick(s, 50);                            // no-op while stopped
    assert(near(ct_animation_value(s), held));
    ct_animation_reset(s);
    assert(ct_animation_elapsed(s) == 0);
    assert(near(ct_animation_value(s), 0.0f));
    ct_animation_destroy(s);

    // ---- update_all registry ----
    g_values.clear();
    const uint32_t before = ct_animation_count();
    CtAnimation r1 = ct_animation_create(0.0f, 100.0f, 100, CT_EASING_LINEAR, &collect, nullptr);
    CtAnimation r2 = ct_animation_create(0.0f, 100.0f, 100, CT_EASING_LINEAR, nullptr, nullptr);
    ct_animation_start(r1);
    ct_animation_start(r2);
    assert(ct_animation_count() == before + 2);
    g_values.clear();
    ct_animation_update_all(50);                         // tick both
    assert(near(ct_animation_value(r1), 50.0f, 1.0f));
    assert(near(ct_animation_value(r2), 50.0f, 1.0f));
    assert(!g_values.empty());
    ct_animation_destroy(r1);
    ct_animation_destroy(r2);
    assert(ct_animation_count() == before);

    // ---- widget conveniences (headless UI) ----
    CtUiContext ctx = ct_ui_create(nullptr, nullptr);
    assert(ctx != nullptr);
    CtWidget slider = ct_widget_create(ctx, "slider");
    ct_widget_set_type(slider, CT_WIDGET_SLIDER);
    ct_slider_set_value(slider, 0.0f);
    CtAnimation wa = ct_animation_slider(slider, 1.0f, 100, CT_EASING_LINEAR);
    assert(wa != nullptr);
    assert(ct_animation_is_running(wa) == 1);
    ct_animation_update_all(100);                        // drive to end
    assert(near(ct_slider_value(slider), 1.0f, 1e-2f));
    ct_animation_destroy(wa);
    ct_widget_destroy(slider);
    ct_ui_destroy(ctx);

    std::printf("test_animation OK\n");
    return 0;
}
