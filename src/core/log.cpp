#include "cetus_internal.h"
#include <cstdio>
#include <mutex>

namespace cetus {
namespace {
std::mutex g_logMutex;
CtLogCallback g_callback = nullptr;
void* g_user = nullptr;

const char* levelName(CtLogLevel level) {
    switch (level) {
    case CT_LOG_DEBUG: return "DEBUG";
    case CT_LOG_INFO:  return "INFO";
    case CT_LOG_WARN:  return "WARN";
    case CT_LOG_ERROR: return "ERROR";
    default:           return "?";
    }
}
} // namespace

void logMessage(CtLogLevel level, const char* message) {
    std::lock_guard<std::mutex> lock(g_logMutex);
    if (g_callback) {
        g_callback(level, message, g_user);
    } else {
        std::fprintf(stderr, "[Cetus][%s] %s\n", levelName(level), message ? message : "");
    }
}

void setLogCallback(CtLogCallback cb, void* user) {
    std::lock_guard<std::mutex> lock(g_logMutex);
    g_callback = cb;
    g_user = user;
}

CtLogCallback getLogCallback() {
    std::lock_guard<std::mutex> lock(g_logMutex);
    return g_callback;
}

} // namespace cetus

extern "C" void ct_set_log_callback(CtLogCallback callback, void* user) {
    cetus::setLogCallback(callback, user);
}
