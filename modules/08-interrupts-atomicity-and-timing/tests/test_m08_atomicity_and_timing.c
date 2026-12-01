#include "../examples/critical_section.h"
#include "../examples/spsc_ring.h"
#include "../examples/sys_tick.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

int main(void) {
    /* 1. Critical section state save/restore */
    CritState outer = criticalSectionEnter();
    assert(outer == 1U);
    CritState inner = criticalSectionEnter();
    assert(inner == 0U);
    criticalSectionExit(inner);
    /* Still masked until outer exit restores 1U */
    CritState checkNested = criticalSectionEnter();
    assert(checkNested == 0U);
    criticalSectionExit(checkNested);
    criticalSectionExit(outer);

    /* 2. sysTick wraparound safety */
    sysTickReset(0xFFFFFFFEUL);
    uint32_t t0 = sysTickGetMs();
    sysTickIsrAdvance(5U);
    assert(sysTickGetMs() == 3UL);
    assert(sysTickElapsedSince(t0) == 5UL);

    /* 3. SPSC ring buffer boundary & wraparound */
    SpscRing ring;
    spscRingInit(NULL);
    spscRingInit(&ring);
    assert(spscRingCount(NULL) == 0U);
    assert(spscRingPushFromIsr(NULL, 1U) == false);

    uint8_t out = 0U;
    assert(spscRingPopFromMain(&ring, &out) == false);
    assert(spscRingPopFromMain(&ring, NULL) == false);

    for (uint8_t i = 0U; i < SPSC_RING_CAPACITY; i++) {
        assert(spscRingPushFromIsr(&ring, (uint8_t)(i + 10U)) == true);
    }
    assert(spscRingCount(&ring) == SPSC_RING_CAPACITY);
    assert(spscRingPushFromIsr(&ring, 99U) == false);

    for (uint8_t i = 0U; i < 6U; i++) {
        assert(spscRingPopFromMain(&ring, &out) == true);
        assert(out == (uint8_t)(i + 10U));
    }
    /* Push again to wrap head index around buffer end */
    for (uint8_t i = 0U; i < 4U; i++) {
        assert(spscRingPushFromIsr(&ring, (uint8_t)(0xE0U + i)) == true);
    }
    assert(spscRingCount(&ring) == (SPSC_RING_CAPACITY - 6U + 4U));

    printf("Module 08 atomicity, ring & tick tests passed.\n");
    return 0;
}
