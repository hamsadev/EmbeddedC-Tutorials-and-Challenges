#include "sys_tick.h"

#include "critical_section.h"

static volatile uint32_t systemTickMs = 0U;

void sysTickReset(uint32_t initialMs) {
    CritState state = criticalSectionEnter();
    systemTickMs = initialMs;
    criticalSectionExit(state);
}

void sysTickIsrAdvance(uint32_t deltaMs) {
    systemTickMs += deltaMs;
}

uint32_t sysTickGetMs(void) {
    /* On 8-bit AVR, a 32-bit volatile read takes 4 instructions and can tear without critical section */
    CritState state = criticalSectionEnter();
    uint32_t snapshot = systemTickMs;
    criticalSectionExit(state);
    return snapshot;
}

uint32_t sysTickElapsedSince(uint32_t startTickMs) {
    uint32_t nowMs = sysTickGetMs();
    /* Unsigned subtraction remains exact even across UINT32_MAX wraparound */
    return (uint32_t)(nowMs - startTickMs);
}
