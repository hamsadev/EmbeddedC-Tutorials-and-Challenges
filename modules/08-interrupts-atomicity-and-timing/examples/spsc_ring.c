#include "spsc_ring.h"

#include "critical_section.h"

#include <stddef.h>

void spscRingInit(SpscRing *ring) {
    if (ring == NULL) {
        return;
    }
    CritState state = criticalSectionEnter();
    ring->head = 0U;
    ring->tail = 0U;
    ring->count = 0U;
    criticalSectionExit(state);
}

bool spscRingPushFromIsr(SpscRing *ring, uint8_t byteVal) {
    if (ring == NULL || ring->count >= SPSC_RING_CAPACITY) {
        return false;
    }
    ring->buffer[ring->head] = byteVal;
    ring->head = (ring->head + 1U) % SPSC_RING_CAPACITY;
    ring->count = ring->count + 1U;
    return true;
}

bool spscRingPopFromMain(SpscRing *ring, uint8_t *outByte) {
    if (ring == NULL || outByte == NULL) {
        return false;
    }
    CritState state = criticalSectionEnter();
    if (ring->count == 0U) {
        criticalSectionExit(state);
        return false;
    }
    *outByte = ring->buffer[ring->tail];
    ring->tail = (ring->tail + 1U) % SPSC_RING_CAPACITY;
    ring->count = ring->count - 1U;
    criticalSectionExit(state);
    return true;
}

size_t spscRingCount(const SpscRing *ring) {
    if (ring == NULL) {
        return 0U;
    }
    CritState state = criticalSectionEnter();
    size_t current = ring->count;
    criticalSectionExit(state);
    return current;
}
