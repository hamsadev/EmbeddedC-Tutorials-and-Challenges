#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool genericSwap(void *a, void *b, size_t elemSize) {
    if (a == NULL || b == NULL || elemSize == 0U) {
        return false;
    }
    if (a == b) {
        return true;
    }
    uint8_t temp[64];
    uint8_t *pa = (uint8_t *)a;
    uint8_t *pb = (uint8_t *)b;
    size_t rem = elemSize;
    while (rem > 0U) {
        size_t chunk = (rem < sizeof(temp)) ? rem : sizeof(temp);
        memcpy(temp, pa, chunk);
        memcpy(pa, pb, chunk);
        memcpy(pb, temp, chunk);
        pa += chunk;
        pb += chunk;
        rem -= chunk;
    }
    return true;
}

bool resizeIntBuffer(int32_t **outBuffer, size_t *outCapacity, size_t newCapacity) {
    if (outBuffer == NULL || outCapacity == NULL) {
        return false;
    }
    if (newCapacity == 0U) {
        free(*outBuffer);
        *outBuffer = NULL;
        *outCapacity = 0U;
        return true;
    }
    if (newCapacity > SIZE_MAX / sizeof(int32_t)) {
        return false;
    }
    int32_t *resized = (int32_t *)realloc(*outBuffer, newCapacity * sizeof(int32_t));
    if (resized == NULL) {
        return false;
    }
    *outBuffer = resized;
    *outCapacity = newCapacity;
    return true;
}

bool binarySearchStrings(const char *const *arr, size_t count, const char *target, size_t *outIndex) {
    if (arr == NULL || target == NULL || outIndex == NULL || count == 0U) {
        return false;
    }
    size_t left = 0U;
    size_t right = count - 1U;
    while (left <= right) {
        size_t mid = left + (right - left) / 2U;
        int cmp = strcmp(arr[mid], target);
        if (cmp == 0) {
            *outIndex = mid;
            return true;
        }
        if (cmp < 0) {
            left = mid + 1U;
        } else {
            if (mid == 0U) {
                break;
            }
            right = mid - 1U;
        }
    }
    return false;
}

bool readUint32Safely(const uint8_t *buffer, size_t bufferLen, size_t offset, uint32_t *outValue) {
    if (buffer == NULL || outValue == NULL) {
        return false;
    }
    if (offset > bufferLen || (bufferLen - offset) < sizeof(uint32_t)) {
        return false;
    }
    memcpy(outValue, buffer + offset, sizeof(uint32_t));
    return true;
}

int main(void) {
    uint8_t bigA[150];
    uint8_t bigB[150];
    memset(bigA, 0x11, sizeof(bigA));
    memset(bigB, 0x22, sizeof(bigB));
    assert(genericSwap(bigA, bigB, sizeof(bigA)));
    assert(bigA[0] == 0x22 && bigA[149] == 0x22);
    assert(bigB[0] == 0x11 && bigB[149] == 0x11);
    assert(genericSwap(NULL, bigB, 4U) == false);

    int32_t *buf = NULL;
    size_t cap = 0U;
    assert(resizeIntBuffer(&buf, &cap, 2U) && cap == 2U);
    buf[0] = 7;
    buf[1] = 9;
    assert(resizeIntBuffer(&buf, &cap, 4U) && cap == 4U && buf[0] == 7 && buf[1] == 9);
    assert(resizeIntBuffer(&buf, &cap, 0U) && buf == NULL && cap == 0U);

    const char *sorted[4] = {"ADC", "GPIO", "SPI", "UART"};
    size_t idx = 0U;
    assert(binarySearchStrings(sorted, 4U, "AAA", &idx) == false); /* mid == 0 guard */
    assert(binarySearchStrings(sorted, 4U, "ADC", &idx) && idx == 0U);
    assert(binarySearchStrings(sorted, 4U, "UART", &idx) && idx == 3U);
    assert(binarySearchStrings(sorted, 0U, "ADC", &idx) == false);

    uint8_t pkt[5] = {0xAAU, 0x01U, 0x02U, 0x03U, 0x04U};
    uint32_t val = 0U;
    assert(readUint32Safely(pkt, sizeof(pkt), 1U, &val));
    assert(readUint32Safely(pkt, sizeof(pkt), 2U, &val) == false);

    printf("Module 03 advanced pointer tests passed.\n");
    return 0;
}
