#ifndef SPSC_RING_H
#define SPSC_RING_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SPSC_RING_CAPACITY 16U

typedef struct {
    uint8_t buffer[SPSC_RING_CAPACITY];
    volatile size_t head;
    volatile size_t tail;
    volatile size_t count;
} SpscRing;

void spscRingInit(SpscRing *ring);
bool spscRingPushFromIsr(SpscRing *ring, uint8_t byteVal);
bool spscRingPopFromMain(SpscRing *ring, uint8_t *outByte);
size_t spscRingCount(const SpscRing *ring);

#endif /* SPSC_RING_H */
