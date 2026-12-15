#include "utils/log.hpp"

#include <raylib.h>

#include <cstdarg>
#include <cstdio>
#include <cstring>

namespace {

constexpr int kMinLogLevel = LOG_INFO;
constexpr int kMessageCapacity = 1024;

bool is_raylib_internal_log(const char* message) {
    if (std::strncmp(message, "    > ", 6) == 0) {
        return true;
    }
    if (std::strncmp(message, "Initializing raylib", 19) == 0) {
        return true;
    }
    if (std::strncmp(message, "Platform backend:", 17) == 0) {
        return true;
    }
    if (std::strncmp(message, "Supported raylib modules:", 25) == 0) {
        return true;
    }

    const char* colon = std::strchr(message, ':');
    if (!colon || colon == message) {
        return false;
    }
    for (const char* p = message; p < colon; ++p) {
        if (*p < 'A' || *p > 'Z') {
            return false;
        }
    }
    return true;
}

const char* level_label(int level) {
    switch (level) {
    case LOG_TRACE: return "TRACE";
    case LOG_DEBUG: return "DEBUG";
    case LOG_INFO: return "INFO";
    case LOG_WARNING: return "WARNING";
    case LOG_ERROR: return "ERROR";
    case LOG_FATAL: return "FATAL";
    default: return "LOG";
    }
}

void trace_log_callback(int level, const char* text, va_list args) {
    char message[kMessageCapacity];
    std::vsnprintf(message, sizeof(message), text, args);

    if (level == LOG_INFO && is_raylib_internal_log(message)) {
        level = LOG_DEBUG;
    }
    if (level < kMinLogLevel) {
        return;
    }

    std::printf("%s: %s\n", level_label(level), message);
    std::fflush(stdout);
}

}

void init_logging() {
    SetTraceLogCallback(trace_log_callback);
    SetTraceLogLevel(LOG_DEBUG);
}
