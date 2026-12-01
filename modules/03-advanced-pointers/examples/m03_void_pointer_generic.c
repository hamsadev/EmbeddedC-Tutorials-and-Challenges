#include <inttypes.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* Generic swap without VLA: swaps in fixed 64-byte chunks */
bool genericSwap(void *a, void *b, size_t elemSize) {
    if (a == NULL || b == NULL || elemSize == 0U) {
        return false;
    }
    if (a == b) {
        return true;
    }

    uint8_t temp[64];
    uint8_t *ptrA = (uint8_t *)a;
    uint8_t *ptrB = (uint8_t *)b;
    size_t remaining = elemSize;

    while (remaining > 0U) {
        size_t chunk = (remaining < sizeof(temp)) ? remaining : sizeof(temp);
        memcpy(temp, ptrA, chunk);
        memcpy(ptrA, ptrB, chunk);
        memcpy(ptrB, temp, chunk);
        ptrA += chunk;
        ptrB += chunk;
        remaining -= chunk;
    }
    return true;
}

int main(void) {
    int32_t x = 100;
    int32_t y = -250;
    genericSwap(&x, &y, sizeof(int32_t));
    printf("Swapped int32_t: x=%" PRId32 ", y=%" PRId32 "\n", x, y);

    double tempA = 23.5;
    double tempB = 41.25;
    genericSwap(&tempA, &tempB, sizeof(double));
    printf("Swapped double : a=%.2f, b=%.2f\n", tempA, tempB);

    return 0;
}
