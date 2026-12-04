#include "application.h"
#include "core/cetus_internal.h"
#include <algorithm>
#include <chrono>
#include <thread>

#ifdef _WIN32
#  include <windows.h>
#endif

namespace {
CtApplication g_instance = nullptr;
}

void destroyTimerData(void* data) {
    delete static_cast<CtTimerData*>(data);
}

extern "C" {

CtApplication ct_app_create(int argc, char** argv, const char* name) {
    auto* app = new CtApplicationImpl();
    app->name = name ? name : "Cetus";
    for (int i = 0; i < argc; ++i) {
        app->args.push_back(argv && argv[i] ? argv[i] : "");
    }
    g_instance = app;
    return app;
}

void ct_app_destroy(CtApplication app) {
    if (!app) return;
    while (!app->timers.empty()) ct_object_destroy(app->timers.back());
    if (g_instance == app) g_instance = nullptr;
    delete app;
}

CtApplication ct_app_instance(void) { return g_instance; }

const char* ct_app_name(CtApplication app) { return app ? app->name.c_str() : nullptr; }

int ct_app_argc(CtApplication app) { return app ? static_cast<int>(app->args.size()) : 0; }

const char* ct_app_arg(CtApplication app, int index) {
    if (!app || index < 0 || index >= static_cast<int>(app->args.size())) return nullptr;
    return app->args[static_cast<size_t>(index)].c_str();
}

void ct_app_add_window(CtApplication app, CtWindow window) {
    if (!app || !window) return;
    if (std::find(app->windows.begin(), app->windows.end(), window) == app->windows.end()) {
        app->windows.push_back(window);
    }
}

void ct_app_remove_window(CtApplication app, CtWindow window) {
    if (!app) return;
    auto& windows = app->windows;
    windows.erase(std::remove(windows.begin(), windows.end(), window), windows.end());
}

void ct_app_set_frame_callback(CtApplication app, CtFrameCallback callback, void* user) {
    if (!app) return;
    app->frameCallback = callback;
    app->frameUser = user;
}

void ct_app_process_events(CtApplication app) {
    if (!app) return;
    for (auto* window : app->windows) ct_window_poll_events(window);
    if (app->frameCallback) app->frameCallback(app->frameUser);
}

int ct_app_exec(CtApplication app) {
    if (!app || app->running) return 1;
    app->running = true;
    app->quitRequested = false;
    while (!app->quitRequested) {
        ct_app_process_events(app);

        const auto now = std::chrono::steady_clock::now();
        for (auto* timer : app->timers) {
            auto* data = static_cast<CtTimerData*>(objectPtr(timer)->data);
            if (!data || !data->active) continue;
            if (now >= data->nextDue) {
                data->nextDue += std::chrono::milliseconds(data->intervalMs);
                ct_object_emit(timer, CT_SIGNAL_TIMEOUT);
            }
        }

        if (app->windows.empty() && app->timers.empty()) break;
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    app->running = false;
    return 0;
}

void ct_app_quit(CtApplication app) {
    if (app) app->quitRequested = true;
}

int ct_app_is_running(CtApplication app) {
    return app && app->running ? 1 : 0;
}

CtTimer ct_timer_create(CtApplication app, uint32_t intervalMs) {
    if (!app || intervalMs == 0) return nullptr;
    auto* data = new CtTimerData();
    data->app = app;
    data->intervalMs = intervalMs;
    CtTimer timer = ct_object_createInternal(nullptr, "timer", CtObjectKind::Plain,
                                             data, &destroyTimerData);
    ct_object_set_class(timer, "CtTimer");
    app->timers.push_back(timer);
    return timer;
}

void ct_timer_destroy(CtTimer timer) {
    if (!timer) return;
    auto* data = static_cast<CtTimerData*>(objectPtr(timer)->data);
    if (data && data->app) {
        auto& timers = data->app->timers;
        timers.erase(std::remove(timers.begin(), timers.end(), timer), timers.end());
    }
    ct_object_destroy(timer);
}

void ct_timer_start(CtTimer timer) {
    if (!timer) return;
    auto* data = static_cast<CtTimerData*>(objectPtr(timer)->data);
    if (!data) return;
    data->active = true;
    data->nextDue = std::chrono::steady_clock::now() + std::chrono::milliseconds(data->intervalMs);
}

void ct_timer_stop(CtTimer timer) {
    if (!timer) return;
    auto* data = static_cast<CtTimerData*>(objectPtr(timer)->data);
    if (data) data->active = false;
}

int ct_timer_is_active(CtTimer timer) {
    if (!timer) return 0;
    auto* data = static_cast<CtTimerData*>(objectPtr(timer)->data);
    return data && data->active ? 1 : 0;
}

int ct_timer_connect(CtTimer timer, CtSlot slot, void* user) {
    return ct_object_connect(timer, CT_SIGNAL_TIMEOUT, nullptr, slot, user);
}

void ct_app_set_clipboard(CtApplication app, const char* text) {
    if (!app || !text) return;
    app->clipboard = text;
#ifdef _WIN32
    if (!OpenClipboard(nullptr)) return;
    EmptyClipboard();
    const int length = MultiByteToWideChar(CP_UTF8, 0, text, -1, nullptr, 0);
    if (length > 0) {
        HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, static_cast<SIZE_T>(length) * sizeof(wchar_t));
        if (memory) {
            wchar_t* target = static_cast<wchar_t*>(GlobalLock(memory));
            MultiByteToWideChar(CP_UTF8, 0, text, -1, target, length);
            GlobalUnlock(memory);
            SetClipboardData(CF_UNICODETEXT, memory);
        }
    }
    CloseClipboard();
#endif
}

const char* ct_app_clipboard(CtApplication app) {
    if (!app) return nullptr;
#ifdef _WIN32
    if (IsClipboardFormatAvailable(CF_UNICODETEXT) && OpenClipboard(nullptr)) {
        HGLOBAL memory = GetClipboardData(CF_UNICODETEXT);
        if (memory) {
            const wchar_t* text = static_cast<const wchar_t*>(GlobalLock(memory));
            if (text) {
                const int length = WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
                if (length > 0) {
                    app->clipboard.resize(static_cast<size_t>(length));
                    WideCharToMultiByte(CP_UTF8, 0, text, -1, app->clipboard.data(), length, nullptr, nullptr);
                    app->clipboard.resize(static_cast<size_t>(length - 1));
                }
            }
            GlobalUnlock(memory);
        }
        CloseClipboard();
    }
#endif
    return app->clipboard.c_str();
}

} // extern "C"
