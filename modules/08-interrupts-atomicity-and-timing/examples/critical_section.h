#ifndef CRITICAL_SECTION_H
#define CRITICAL_SECTION_H

#include <stdint.h>

typedef uint8_t CritState;

CritState criticalSectionEnter(void);
void criticalSectionExit(CritState savedState);

#endif /* CRITICAL_SECTION_H */
