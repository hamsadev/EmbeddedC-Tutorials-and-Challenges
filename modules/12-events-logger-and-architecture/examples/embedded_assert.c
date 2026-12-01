#include "embedded_assert.h"

#include "logger.h"

#include <inttypes.h>
#include <stddef.h>

static FaultHookFn activeFaultHook = NULL;

/* Keep only the source basename so the fault log is short, buffer-safe, and
 * independent of the absolute build path (which differs per machine/CI). */
static const char *baseName(const char *path) {
    if (path == NULL) {
        return "unknown";
    }
    const char *sep = NULL;
    for (const char *p = path; *p != '\0'; p++) {
        if (*p == '/' || *p == '\\') {
            sep = p;
        }
    }
    return (sep != NULL) ? (sep + 1) : path;
}

void embeddedAssertSetHook(FaultHookFn hook) {
    activeFaultHook = hook;
}

void embeddedAssertFail(const char *file, uint32_t line, const char *expr) {
    const char *safeFile = (file != NULL) ? file : "unknown";
    const char *safeExpr = (expr != NULL) ? expr : "false";
    LOG_ERROR("ASSERT FAILED at %s:%" PRIu32 " (%s)", baseName(safeFile), line, safeExpr);

    if (activeFaultHook != NULL) {
        activeFaultHook(safeFile, line, safeExpr);
    }
    /* On real MCU firmware (AVR wdt / STM32 IWDG), transition to Safe State and reset cleanly */
}
