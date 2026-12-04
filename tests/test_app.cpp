#include <cetus/application.h>
#include <cassert>
#include <cstdio>
#include <string>

static int g_frames = 0;
static int g_timeouts = 0;

static void onFrame(void*) {
    ++g_frames;
    if (g_frames >= 60) ct_app_quit(ct_app_instance());
}

static void onTimeout(CtObject, CtSignal, void*) { ++g_timeouts; }

int main() {
    char arg0[] = "cetus_test";
    char* argv[] = { arg0 };
    CtApplication app = ct_app_create(1, argv, "test");
    assert(app != nullptr);
    assert(ct_app_instance() == app);
    assert(std::string(ct_app_arg(app, 0)) == "cetus_test");

    CtTimer timer = ct_timer_create(app, 5);
    assert(timer != nullptr);
    assert(ct_timer_connect(timer, &onTimeout, nullptr) != 0);
    ct_timer_start(timer);
    assert(ct_timer_is_active(timer));

    ct_app_set_frame_callback(app, &onFrame, nullptr);
    assert(ct_app_exec(app) == 0);
    assert(g_frames >= 60);
    assert(g_timeouts > 0);

    ct_timer_stop(timer);
    assert(!ct_timer_is_active(timer));
    ct_timer_destroy(timer);

    ct_app_set_clipboard(app, "hello");
    assert(std::string(ct_app_clipboard(app)) == "hello");

    ct_app_destroy(app);
    assert(ct_app_instance() == nullptr);
    std::printf("Cetus application test passed (%d frames, %d timeouts)\n", g_frames, g_timeouts);
    return 0;
}
