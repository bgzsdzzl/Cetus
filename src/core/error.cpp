#include "cetus_internal.h"
#include <mutex>
#include <cstring>

namespace cetus {
namespace {
thread_local std::string g_lastError = "no error";
}

void setLastError(const std::string& message) { g_lastError = message; }

const char* lastError() { return g_lastError.c_str(); }

} // namespace cetus

extern "C" const char* ct_last_error(void) { return cetus::lastError(); }
