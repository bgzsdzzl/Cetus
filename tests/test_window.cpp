#include <cetus/cetus.h>
#include <cassert>
#include <cstdio>

int main() {
    CtWindowDesc desc{ 320, 240, "Cetus window test" };
    CtWindow window = nullptr;
    const CtResult r = ct_window_create_with_flags(&desc,
        CT_WINDOW_FRAMELESS | CT_WINDOW_FULLSCREEN, &window);
    if (r == CT_ERR_PLATFORM) {
        std::printf("window unavailable; skipped\n");
        return 0;
    }
    assert(r == CT_OK);
    assert(window != nullptr);
    assert(ct_window_frameless(window) == 1);
    assert(ct_window_fullscreen(window) == 1);
    ct_window_poll_events(window);
    ct_window_set_fullscreen(window, 0);
    assert(ct_window_fullscreen(window) == 0);
    ct_window_set_frameless(window, 0);
    assert(ct_window_frameless(window) == 0);
    ct_window_set_frameless(window, 1);
    assert(ct_window_frameless(window) == 1);
    ct_window_destroy(window);
    std::printf("window frameless/fullscreen test passed\n");
    return 0;
}
