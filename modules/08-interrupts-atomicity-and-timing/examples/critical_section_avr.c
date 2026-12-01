#include "critical_section.h"

#include <avr/interrupt.h>
#include <avr/io.h>

CritState criticalSectionEnter(void) {
    CritState savedSreg = SREG;
    cli();
    return savedSreg;
}

void criticalSectionExit(CritState savedState) {
    /* Restores I-bit only if interrupts were previously enabled */
    SREG = savedState;
}
