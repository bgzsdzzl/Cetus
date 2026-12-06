/* Cetus CtClock — monotonic timing + frame pacing. C++20, C ABI. */
#ifndef CETUS_CLOCK_H_INCLUDED
#define CETUS_CLOCK_H_INCLUDED

#include "cetus/cetus.h"
#include <cstdint>

#ifdef __cplusplus
extern "C" {
#define CT_NOEXCEPT noexcept
#else
#define CT_NOEXCEPT
#endif

/* monotonic time since an arbitrary epoch */
CT_API uint64_t ct_clock_now_ns(void) CT_NOEXCEPT;
CT_API uint64_t ct_clock_now_us(void) CT_NOEXCEPT;
CT_API uint64_t ct_clock_now_ms(void) CT_NOEXCEPT;
CT_API double   ct_clock_now_seconds(void) CT_NOEXCEPT;
/* wall-clock UTC unix time (non-monotonic) */
CT_API int64_t  ct_clock_unix_ms(void) CT_NOEXCEPT;

typedef struct CtStopwatchImpl* CtStopwatch;
CT_API CtStopwatch ct_stopwatch_create(void) CT_NOEXCEPT;
CT_API void ct_stopwatch_destroy(CtStopwatch w) CT_NOEXCEPT;
CT_API void ct_stopwatch_start(CtStopwatch w) CT_NOEXCEPT;
CT_API void ct_stopwatch_stop(CtStopwatch w) CT_NOEXCEPT;
CT_API void ct_stopwatch_reset(CtStopwatch w) CT_NOEXCEPT;
CT_API double ct_stopwatch_elapsed_seconds(CtStopwatch w) CT_NOEXCEPT;
CT_API int ct_stopwatch_running(CtStopwatch w) CT_NOEXCEPT;

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* CETUS_CLOCK_H_INCLUDED */
