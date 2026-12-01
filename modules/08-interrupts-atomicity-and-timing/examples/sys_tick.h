#ifndef SYS_TICK_H
#define SYS_TICK_H

#include <stdint.h>

void sysTickReset(uint32_t initialMs);
void sysTickIsrAdvance(uint32_t deltaMs);
uint32_t sysTickGetMs(void);
uint32_t sysTickElapsedSince(uint32_t startTickMs);

#endif /* SYS_TICK_H */
