/* Cetus CtClock. C++20, exception-safe across C ABI. */
#include "cetus/clock.h"

#include <chrono>
#include <cstdint>
#include <new>

namespace { using Steady = std::chrono::steady_clock; using System = std::chrono::system_clock; }

struct CtStopwatchImpl {
    Steady::time_point start = Steady::now();
    double accumulated = 0.0; // seconds banked while stopped
    bool running = false;
};

extern "C" {

uint64_t ct_clock_now_ns(void) noexcept { return (uint64_t)std::chrono::duration_cast<std::chrono::nanoseconds>(Steady::now().time_since_epoch()).count(); }
uint64_t ct_clock_now_us(void) noexcept { return (uint64_t)std::chrono::duration_cast<std::chrono::microseconds>(Steady::now().time_since_epoch()).count(); }
uint64_t ct_clock_now_ms(void) noexcept { return (uint64_t)std::chrono::duration_cast<std::chrono::milliseconds>(Steady::now().time_since_epoch()).count(); }
double ct_clock_now_seconds(void) noexcept { return std::chrono::duration<double>(Steady::now().time_since_epoch()).count(); }
int64_t ct_clock_unix_ms(void) noexcept { return (int64_t)std::chrono::duration_cast<std::chrono::milliseconds>(System::now().time_since_epoch()).count(); }

CtStopwatch ct_stopwatch_create(void) noexcept { return new (std::nothrow) CtStopwatchImpl(); }
void ct_stopwatch_destroy(CtStopwatch w) noexcept { delete w; }

void ct_stopwatch_start(CtStopwatch w) noexcept { if (!w || w->running) return; w->start = Steady::now(); w->running = true; }

void ct_stopwatch_stop(CtStopwatch w) noexcept {
    if (!w || !w->running) return;
    w->accumulated += std::chrono::duration<double>(Steady::now() - w->start).count();
    w->running = false;
}

void ct_stopwatch_reset(CtStopwatch w) noexcept { if (w) { w->accumulated = 0.0; w->start = Steady::now(); w->running = false; } }

double ct_stopwatch_elapsed_seconds(CtStopwatch w) noexcept {
    if (!w) return 0.0;
    double t = w->accumulated;
    if (w->running) t += std::chrono::duration<double>(Steady::now() - w->start).count();
    return t;
}

int ct_stopwatch_running(CtStopwatch w) noexcept { return w && w->running ? 1 : 0; }

} /* extern "C" */
