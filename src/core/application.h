#pragma once

#include "cetus/application.h"
#include "core/object.h"
#include <chrono>
#include <string>
#include <vector>

struct CtStyleImpl;
using CtStyle = CtStyleImpl*;

struct CtTimerData {
    CtApplication app = nullptr;
    uint32_t intervalMs = 1000;
    bool active = false;
    std::chrono::steady_clock::time_point nextDue{};
};

struct CtApplicationImpl {
    std::string name;
    std::vector<std::string> args;
    std::vector<CtWindow> windows;
    std::vector<CtTimer> timers;
    std::string clipboard;
    CtFrameCallback frameCallback = nullptr;
    void* frameUser = nullptr;
    bool running = false;
    bool quitRequested = false;
    CtStyle style = nullptr;
};

void destroyTimerData(void* data);
