#include "critical_section.h"
#include "spsc_ring.h"
#include "sys_tick.h"

#include <inttypes.h>
#include <stdio.h>

int main(void) {
    /* 1. Atomic tick & UINT32_MAX wraparound-safe elapsed calculation */
    sysTickReset(0xFFFFFFFCUL); /* 4 ms before 32-bit overflow */
    uint32_t startMs = sysTickGetMs();
    sysTickIsrAdvance(7U); /* Wraps around to 0x00000003 */
    uint32_t nowMs = sysTickGetMs();
    uint32_t elapsedMs = sysTickElapsedSince(startMs);
    printf("Tick wraparound: start=0x%08" PRIX32 " now=0x%08" PRIX32 " elapsed=%" PRIu32 " ms\n",
           startMs, nowMs, elapsedMs);

    /* 2. SPSC Ring Buffer: simulated ISR producer -> Main consumer */
    SpscRing rxRing;
    spscRingInit(&rxRing);
    spscRingPushFromIsr(&rxRing, 0xA1U);
    spscRingPushFromIsr(&rxRing, 0xB2U);
    spscRingPushFromIsr(&rxRing, 0xC3U);

    printf("SPSC ring count before pop: %zu\n", spscRingCount(&rxRing));
    printf("SPSC popped bytes:");
    uint8_t byteVal = 0U;
    while (spscRingPopFromMain(&rxRing, &byteVal)) {
        printf(" %02X", (unsigned int)byteVal);
    }
    printf("\n");

    return 0;
}
