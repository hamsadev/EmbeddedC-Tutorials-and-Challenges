#ifndef LOGGER_H
#define LOGGER_H

#include <stdint.h>

#ifndef LOG_ENABLED
#define LOG_ENABLED 1
#endif

typedef enum {
    LOG_LEVEL_INFO = 0,
    LOG_LEVEL_ERROR
} LogLevel;

typedef void (*LogOutputFn)(const char *formattedLine);

void loggerSetOutput(LogOutputFn outputFn);
void logMessage(LogLevel level, const char *file, uint32_t line, const char *fmt, ...);

#if LOG_ENABLED
/* ISO C11 variadic macro passing format + args cleanly without GNU extensions */
#define LOG_INFO(...)  logMessage(LOG_LEVEL_INFO, __FILE__, (uint32_t)__LINE__, __VA_ARGS__)
#define LOG_ERROR(...) logMessage(LOG_LEVEL_ERROR, __FILE__, (uint32_t)__LINE__, __VA_ARGS__)
#else
#define LOG_INFO(...)  ((void)0)
#define LOG_ERROR(...) ((void)0)
#endif

#endif /* LOGGER_H */
