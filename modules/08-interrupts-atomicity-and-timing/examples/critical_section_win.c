#include "critical_section.h"

/* Host simulation tracks interrupt-enable flag (1 = enabled, 0 = masked) */
static volatile uint8_t hostIrqEnabled = 1U;

CritState criticalSectionEnter(void) {
    CritState prev = hostIrqEnabled;
    hostIrqEnabled = 0U;
    return prev;
}

void criticalSectionExit(CritState savedState) {
    hostIrqEnabled = savedState;
}
