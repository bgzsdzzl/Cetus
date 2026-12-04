#pragma once

#include "cetus/cetus.h"
#include <string>

namespace cetus {

void setLastError(const std::string& message);
const char* lastError();

void logMessage(CtLogLevel level, const char* message);

} // namespace cetus
