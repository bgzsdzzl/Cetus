/* Cetus animation: easing curves + tween engine over numeric values.
 *
 * Pure C ABI, no rendering dependency. Drive any float property: create a
 * CtAnimation, then call ct_animation_tick / ct_animation_update_all with the
 * elapsed milliseconds each frame. A callback receives the eased value.
 */
#ifndef CETUS_ANIMATION_H_INCLUDED
#define CETUS_ANIMATION_H_INCLUDED

#include "cetus/cetus.h"
#include "cetus/ui.h"

#ifdef __cplusplus
extern "C" {
#define CT_NOEXCEPT noexcept
#else
#define CT_NOEXCEPT
#endif

typedef struct CtAnimationImpl* CtAnimation;

typedef enum CtEasing {
    CT_EASING_LINEAR = 0,
    CT_EASING_EASE_IN_QUAD = 1,
    CT_EASING_EASE_OUT_QUAD = 2,
    CT_EASING_EASE_IN_OUT_QUAD = 3,
    CT_EASING_EASE_IN_CUBIC = 4,
    CT_EASING_EASE_OUT_CUBIC = 5,
    CT_EASING_EASE_IN_OUT_CUBIC = 6,
    CT_EASING_EASE_IN_SINE = 7,
    CT_EASING_EASE_OUT_SINE = 8,
    CT_EASING_EASE_IN_OUT_SINE = 9,
    CT_EASING_EASE_IN_EXPO = 10,
    CT_EASING_EASE_OUT_EXPO = 11,
    CT_EASING_EASE_OUT_BACK = 12,
    CT_EASING_EASE_OUT_ELASTIC = 13,
    CT_EASING_EASE_OUT_BOUNCE = 14,
    CT_EASING_SPRING = 15,
    CT_EASING_COUNT = 16
} CtEasing;

/* Called every tick with the current eased value. `anim` is the animation. */
typedef void (*CtAnimationCallback)(CtAnimation anim, float value, void* user);

/* Evaluate an easing curve. t is clamped to [0,1]; result maps 0->0, 1->1. */
CT_API float ct_easing_eval(CtEasing easing, float t) CT_NOEXCEPT;

/* Create a tween from `from` to `to` over `durationMs`. Not started until
 * ct_animation_start. `durationMs == 0` jumps to `to` immediately on start. */
CT_API CtAnimation ct_animation_create(float from, float to, uint32_t durationMs,
                                       CtEasing easing,
                                       CtAnimationCallback callback, void* user) CT_NOEXCEPT;
CT_API void  ct_animation_destroy(CtAnimation anim) CT_NOEXCEPT;

CT_API void  ct_animation_set_callback(CtAnimation anim, CtAnimationCallback callback, void* user) CT_NOEXCEPT;
CT_API void  ct_animation_set_range(CtAnimation anim, float from, float to) CT_NOEXCEPT;
CT_API void  ct_animation_set_duration(CtAnimation anim, uint32_t durationMs) CT_NOEXCEPT;
CT_API void  ct_animation_set_easing(CtAnimation anim, CtEasing easing) CT_NOEXCEPT;
CT_API void  ct_animation_set_loop(CtAnimation anim, int loop) CT_NOEXCEPT;        /* repeat forever */
CT_API void  ct_animation_set_pingpong(CtAnimation anim, int pingpong) CT_NOEXCEPT; /* reverse each cycle */

CT_API void  ct_animation_start(CtAnimation anim) CT_NOEXCEPT;   /* (re)start from beginning, emit first value */
CT_API void  ct_animation_stop(CtAnimation anim) CT_NOEXCEPT;    /* pause, keep current value */
CT_API void  ct_animation_reset(CtAnimation anim) CT_NOEXCEPT;   /* stop + rewind to `from` */
CT_API int   ct_animation_is_running(CtAnimation anim) CT_NOEXCEPT;

/* Advance by `dtMs`. Returns 1 while still running, 0 when finished/inactive.
 * Emits callback with the new value. No-op returning 0 for NULL. */
CT_API int   ct_animation_tick(CtAnimation anim, uint32_t dtMs) CT_NOEXCEPT;

CT_API float ct_animation_value(CtAnimation anim) CT_NOEXCEPT;       /* current eased value */
CT_API float ct_animation_progress(CtAnimation anim) CT_NOEXCEPT;    /* 0..1 raw progress */
CT_API uint32_t ct_animation_elapsed(CtAnimation anim) CT_NOEXCEPT;  /* ms */

/* ---- global registry (optional) ---- */
/* Every created animation is tracked. Tick them all at once from your frame
 * callback. Destroyed animations are removed automatically. */
CT_API void  ct_animation_update_all(uint32_t dtMs) CT_NOEXCEPT;   /* tick every tracked animation */
CT_API uint32_t ct_animation_count(void) CT_NOEXCEPT;              /* number tracked */

/* ---- Cetus widget conveniences ---- */
/* Animate a built-in numeric widget property. Reads current value as `from`.
 * Returns the animation (tracked); drive with ct_animation_update_all. */
CT_API CtAnimation ct_animation_slider(CtWidget widget, float to, uint32_t durationMs, CtEasing easing) CT_NOEXCEPT;
CT_API CtAnimation ct_animation_progress_bar(CtWidget widget, float to, uint32_t durationMs, CtEasing easing) CT_NOEXCEPT;
CT_API CtAnimation ct_animation_scroll(CtWidget widget, float to, uint32_t durationMs, CtEasing easing) CT_NOEXCEPT;

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CETUS_ANIMATION_H_INCLUDED */
