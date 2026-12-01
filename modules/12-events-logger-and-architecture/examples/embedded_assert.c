#include "embedded_assert.h"

#include "logger.h"

#include <inttypes.h>
#include <stddef.h>

static FaultHookFn activeFaultHook = NULL;

void embeddedAssertSetHook(FaultHookFn hook) {
    activeFaultHook = hook;
}

void embeddedAssertFail(const char *file, uint32_t line, const char *expr) {
    const char *safeFile = (file != NULL) ? file : "unknown";
    const char *safeExpr = (expr != NULL) ? expr : "false";
    LOG_ERROR("ASSERT FAILED at %s:%" PRIu32 " (%s)", safeFile, line, safeExpr);

    if (activeFaultHook != NULL) {
        activeFaultHook(safeFile, line, safeExpr);
    }
    /* On real MCU firmware (AVR wdt / STM32 IWDG), transition to Safe State and reset cleanly */
}
