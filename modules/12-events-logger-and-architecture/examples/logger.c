#include "logger.h"

#include <inttypes.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static LogOutputFn activeOutputFn = NULL;

static const char *extractBaseName(const char *path) {
    if (path == NULL) {
        return "unknown";
    }
    const char *slash = strrchr(path, '/');
    const char *backslash = strrchr(path, '\\');
    const char *sep = slash;
    if (backslash != NULL && (sep == NULL || backslash > sep)) {
        sep = backslash;
    }
    return (sep != NULL) ? (sep + 1) : path;
}

void loggerSetOutput(LogOutputFn outputFn) {
    activeOutputFn = outputFn;
}

void logMessage(LogLevel level, const char *file, uint32_t line, const char *fmt, ...) {
    if (fmt == NULL) {
        return;
    }

    char messageBuf[96];
    char lineBuf[160];

    va_list args;
    va_start(args, fmt);
    vsnprintf(messageBuf, sizeof(messageBuf), fmt, args);
    va_end(args);

    const char *tag = (level == LOG_LEVEL_ERROR) ? "ERR" : "INF";
    snprintf(lineBuf, sizeof(lineBuf), "[%s] %s:%" PRIu32 " | %s",
             tag, extractBaseName(file), line, messageBuf);

    if (activeOutputFn != NULL) {
        activeOutputFn(lineBuf);
    } else {
        printf("%s\n", lineBuf);
    }
}
