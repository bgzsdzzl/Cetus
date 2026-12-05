/* Cetus animation engine. C++20, exception-safe across the C ABI. */
#include "cetus/animation.h"
#include "core/cetus_internal.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <new>
#include <vector>

struct CtAnimationImpl {
    float from = 0.0f;
    float to = 1.0f;
    uint32_t durationMs = 1000;
    CtEasing easing = CT_EASING_LINEAR;
    CtAnimationCallback callback = nullptr;
    void* user = nullptr;
    uint32_t elapsedMs = 0;
    bool running = false;
    bool loop = false;
    bool pingpong = false;
    bool reversed = false;
    float value = 0.0f; /* current eased value */
};

namespace {

constexpr float kPi = 3.14159265358979323846f;
constexpr float kTwoPi = 2.0f * kPi;

float clamp01(float t) { return t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t); }

/* ---- easing curves: t in [0,1], 0->0, 1->1 (SPRING may overshoot) ---- */
float ease(CtEasing easing, float t) {
    t = clamp01(t);
    switch (easing) {
        case CT_EASING_LINEAR:
            return t;
        case CT_EASING_EASE_IN_QUAD:
            return t * t;
        case CT_EASING_EASE_OUT_QUAD:
            return t * (2.0f - t);
        case CT_EASING_EASE_IN_OUT_QUAD:
            return t < 0.5f ? 2.0f * t * t : -1.0f + (4.0f - 2.0f * t) * t;
        case CT_EASING_EASE_IN_CUBIC:
            return t * t * t;
        case CT_EASING_EASE_OUT_CUBIC: {
            const float u = t - 1.0f;
            return u * u * u + 1.0f;
        }
        case CT_EASING_EASE_IN_OUT_CUBIC:
            return t < 0.5f ? 4.0f * t * t * t
                            : 1.0f + 4.0f * (t - 1.0f) * (t - 1.0f) * (t - 1.0f);
        case CT_EASING_EASE_IN_SINE:
            return 1.0f - std::cos(t * kPi * 0.5f);
        case CT_EASING_EASE_OUT_SINE:
            return std::sin(t * kPi * 0.5f);
        case CT_EASING_EASE_IN_OUT_SINE:
            return 0.5f * (1.0f - std::cos(kPi * t));
        case CT_EASING_EASE_IN_EXPO:
            return t <= 0.0f ? 0.0f : std::pow(2.0f, 10.0f * (t - 1.0f));
        case CT_EASING_EASE_OUT_EXPO:
            return t >= 1.0f ? 1.0f : 1.0f - std::pow(2.0f, -10.0f * t);
        case CT_EASING_EASE_OUT_BACK: {
            const float c1 = 1.70158f;
            const float c3 = c1 + 1.0f;
            const float u = t - 1.0f;
            return 1.0f + c3 * u * u * u + c1 * u * u;
        }
        case CT_EASING_EASE_OUT_ELASTIC: {
            if (t <= 0.0f) return 0.0f;
            if (t >= 1.0f) return 1.0f;
            const float c4 = kTwoPi / 3.0f;
            return std::pow(2.0f, -10.0f * t) * std::sin((t * 10.0f - 0.75f) * c4) + 1.0f;
        }
        case CT_EASING_EASE_OUT_BOUNCE: {
            float x = t;
            const float n1 = 7.5625f;
            const float d1 = 2.75f;
            if (x < 1.0f / d1) return n1 * x * x;
            if (x < 2.0f / d1) { x -= 1.5f / d1; return n1 * x * x + 0.75f; }
            if (x < 2.5f / d1) { x -= 2.25f / d1; return n1 * x * x + 0.9375f; }
            x -= 2.625f / d1; return n1 * x * x + 0.984375f;
        }
        case CT_EASING_SPRING: {
            /* closed-form damped oscillation; overshoots, settles to 1 */
            if (t <= 0.0f) return 0.0f;
            if (t >= 1.0f) return 1.0f;
            const float lambda = 6.0f;
            const float omega = 1.5f * kTwoPi;
            return 1.0f - std::exp(-lambda * t) * std::cos(omega * t);
        }
        case CT_EASING_COUNT:
        default:
            return t;
    }
}

float lerp(float a, float b, float t) { return a + (b - a) * t; }

float rawProgress(const CtAnimationImpl* a) {
    if (a->durationMs == 0) return 1.0f;
    const float p = static_cast<float>(a->elapsedMs) / static_cast<float>(a->durationMs);
    return clamp01(p);
}

float computeValue(const CtAnimationImpl* a) {
    float p = rawProgress(a);
    if (a->reversed) p = 1.0f - p;
    return lerp(a->from, a->to, ease(a->easing, p));
}

/* user callbacks must never unwind across the C ABI */
void emit(CtAnimation a) noexcept {
    if (!a || !a->callback) return;
    const float v = a->value;
    try {
        a->callback(a, v, a->user);
    } catch (...) {
        /* swallow: a user callback cannot break the C ABI */
    }
}

/* ---- global registry ---- */
std::vector<CtAnimation>& registry() {
    static std::vector<CtAnimation> v;
    return v;
}

void registryAdd(CtAnimation a) noexcept {
    try {
        registry().push_back(a);
    } catch (...) {
        /* tracking is best-effort; manual ticking still works */
    }
}

void registryRemove(CtAnimation a) noexcept {
    auto& v = registry();
    v.erase(std::remove(v.begin(), v.end(), a), v.end());
}

/* ---- widget conveniences ---- */
void onSliderValue(CtAnimation, float value, void* user) {
    ct_slider_set_value(static_cast<CtWidget>(user), value);
}
void onProgressValue(CtAnimation, float value, void* user) {
    ct_progress_set_value(static_cast<CtWidget>(user), value);
}
void onScrollValue(CtAnimation, float value, void* user) {
    ct_scroll_set_offset(static_cast<CtWidget>(user), value);
}

CtAnimation animateWidget(CtWidget widget, float from, float to, uint32_t durationMs,
                          CtEasing easing, CtAnimationCallback cb) noexcept {
    if (!widget) return nullptr;
    CtAnimation a = ct_animation_create(from, to, durationMs, easing, cb, widget);
    if (a) ct_animation_start(a);
    return a;
}

} // namespace

extern "C" {

float ct_easing_eval(CtEasing easing, float t) noexcept {
    return ease(easing, t);
}

CtAnimation ct_animation_create(float from, float to, uint32_t durationMs,
                                CtEasing easing,
                                CtAnimationCallback callback, void* user) noexcept {
    CtAnimationImpl* a = new (std::nothrow) CtAnimationImpl();
    if (!a) return nullptr;
    a->from = from;
    a->to = to;
    a->durationMs = durationMs;
    a->easing = (easing >= 0 && easing < CT_EASING_COUNT) ? easing : CT_EASING_LINEAR;
    a->callback = callback;
    a->user = user;
    a->value = from;
    registryAdd(a);
    return a;
}

void ct_animation_destroy(CtAnimation anim) noexcept {
    if (!anim) return;
    registryRemove(anim);
    delete anim;
}

void ct_animation_set_callback(CtAnimation anim, CtAnimationCallback callback, void* user) noexcept {
    if (!anim) return;
    anim->callback = callback;
    anim->user = user;
}

void ct_animation_set_range(CtAnimation anim, float from, float to) noexcept {
    if (!anim) return;
    anim->from = from;
    anim->to = to;
    anim->value = computeValue(anim);
}

void ct_animation_set_duration(CtAnimation anim, uint32_t durationMs) noexcept {
    if (!anim) return;
    anim->durationMs = durationMs;
}

void ct_animation_set_easing(CtAnimation anim, CtEasing easing) noexcept {
    if (!anim) return;
    anim->easing = (easing >= 0 && easing < CT_EASING_COUNT) ? easing : CT_EASING_LINEAR;
}

void ct_animation_set_loop(CtAnimation anim, int loop) noexcept {
    if (anim) anim->loop = loop != 0;
}

void ct_animation_set_pingpong(CtAnimation anim, int pingpong) noexcept {
    if (anim) anim->pingpong = pingpong != 0;
}

void ct_animation_start(CtAnimation anim) noexcept {
    if (!anim) return;
    anim->elapsedMs = 0;
    anim->running = true;
    anim->reversed = false;
    anim->value = anim->durationMs == 0 ? anim->to : anim->from;
    if (anim->durationMs == 0) {
        anim->running = false;
        emit(anim);
        return;
    }
    /* recompute (not reversed yet) and emit first frame */
    anim->value = computeValue(anim);
    emit(anim);
}

void ct_animation_stop(CtAnimation anim) noexcept {
    if (anim) anim->running = false;
}

void ct_animation_reset(CtAnimation anim) noexcept {
    if (!anim) return;
    anim->running = false;
    anim->elapsedMs = 0;
    anim->reversed = false;
    anim->value = anim->from;
}

int ct_animation_is_running(CtAnimation anim) noexcept {
    return anim && anim->running ? 1 : 0;
}

int ct_animation_tick(CtAnimation anim, uint32_t dtMs) noexcept {
    if (!anim || !anim->running) return 0;

    if (anim->durationMs == 0) {
        anim->value = anim->to;
        anim->running = false;
        emit(anim);
        return 0;
    }

    anim->elapsedMs += dtMs;

    if (anim->elapsedMs >= anim->durationMs) {
        if (anim->loop) {
            /* one tick may cross several cycles; wrap remainder, toggle pingpong by parity */
            const uint32_t total = anim->elapsedMs;
            const uint32_t cyclesCrossed = total / anim->durationMs; /* >= 1 */
            const uint32_t rem = total % anim->durationMs;
            if (anim->pingpong && (cyclesCrossed & 1u)) anim->reversed = !anim->reversed;
            anim->elapsedMs = rem;
            anim->value = computeValue(anim);
            emit(anim);
            return 1;
        }
        anim->elapsedMs = anim->durationMs;
        anim->value = computeValue(anim);
        emit(anim);
        anim->running = false;
        return 0;
    }

    anim->value = computeValue(anim);
    emit(anim);
    return 1;
}

float ct_animation_value(CtAnimation anim) noexcept {
    return anim ? anim->value : 0.0f;
}

float ct_animation_progress(CtAnimation anim) noexcept {
    return anim ? rawProgress(anim) : 0.0f;
}

uint32_t ct_animation_elapsed(CtAnimation anim) noexcept {
    return anim ? anim->elapsedMs : 0u;
}

void ct_animation_update_all(uint32_t dtMs) noexcept {
    /* copy: callbacks may destroy animations */
    std::vector<CtAnimation> snapshot;
    try {
        snapshot = registry();
    } catch (...) {
        return;
    }
    for (CtAnimation a : snapshot) {
        /* re-validate: a may have been destroyed earlier in this batch */
        const auto& v = registry();
        if (std::find(v.begin(), v.end(), a) == v.end()) continue;
        ct_animation_tick(a, dtMs);
    }
}

uint32_t ct_animation_count(void) noexcept {
    return static_cast<uint32_t>(registry().size());
}

CtAnimation ct_animation_slider(CtWidget widget, float to, uint32_t durationMs, CtEasing easing) noexcept {
    if (!widget) return nullptr;
    const float from = ct_slider_value(widget);
    return animateWidget(widget, from, to, durationMs, easing, &onSliderValue);
}

CtAnimation ct_animation_progress_bar(CtWidget widget, float to, uint32_t durationMs, CtEasing easing) noexcept {
    if (!widget) return nullptr;
    const float from = ct_progress_value(widget);
    return animateWidget(widget, from, to, durationMs, easing, &onProgressValue);
}

CtAnimation ct_animation_scroll(CtWidget widget, float to, uint32_t durationMs, CtEasing easing) noexcept {
    if (!widget) return nullptr;
    const float from = ct_scroll_offset(widget);
    return animateWidget(widget, from, to, durationMs, easing, &onScrollValue);
}

} /* extern "C" */
