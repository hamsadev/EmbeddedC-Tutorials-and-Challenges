#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Out-parameter with ** and leak-safe realloc pattern */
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
        /* Original *outBuffer remains valid and is NOT leaked */
        return false;
    }

    *outBuffer = resized;
    *outCapacity = newCapacity;
    return true;
}

int compareCStrings(const char *a, const char *b) {
    while (*a != '\0' && (unsigned char)*a == (unsigned char)*b) {
        a++;
        b++;
    }
    unsigned char ca = (unsigned char)*a;
    unsigned char cb = (unsigned char)*b;
    return (ca > cb) - (ca < cb);
}

bool sortStringArray(const char **arr, size_t count, bool ascending) {
    if (arr == NULL) {
        return false;
    }
    if (count < 2U) {
        return true;
    }
    for (size_t i = 0U; i < count - 1U; i++) {
        for (size_t j = 0U; j < count - 1U - i; j++) {
            int cmp = compareCStrings(arr[j], arr[j + 1U]);
            bool shouldSwap = ascending ? (cmp > 0) : (cmp < 0);
            if (shouldSwap) {
                const char *tmp = arr[j];
                arr[j] = arr[j + 1U];
                arr[j + 1U] = tmp;
            }
        }
    }
    return true;
}

int main(void) {
    int32_t *samples = NULL;
    size_t capacity = 0U;

    if (resizeIntBuffer(&samples, &capacity, 3U)) {
        samples[0] = 10;
        samples[1] = 20;
        samples[2] = 30;
        printf("Buffer resized to %zu: [%d, %d, %d]\n",
               capacity, (int)samples[0], (int)samples[1], (int)samples[2]);
    }
    resizeIntBuffer(&samples, &capacity, 0U);

    const char *peripherals[4] = {"UART", "I2C", "SPI", "ADC"};
    sortStringArray(peripherals, 4U, true);
    printf("Sorted strings:");
    for (size_t i = 0U; i < 4U; i++) {
        printf(" %s", peripherals[i]);
    }
    printf("\n");

    /* Safe unaligned read via memcpy (avoids strict aliasing & alignment UB) */
    uint8_t rawPacket[6] = {0xAAU, 0x78U, 0x56U, 0x34U, 0x12U, 0x55U};
    uint32_t decoded = 0U;
    memcpy(&decoded, &rawPacket[1], sizeof(decoded));
    printf("Safe memcpy unaligned read: 0x%08X\n", (unsigned int)decoded);

    return 0;
}
