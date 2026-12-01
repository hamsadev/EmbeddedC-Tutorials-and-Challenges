#include <ctype.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

int64_t sumArrayReadOnly(const int32_t *arr, size_t size) {
    if (arr == NULL || size == 0U) {
        return 0;
    }
    int64_t total = 0;
    for (size_t i = 0U; i < size; i++) {
        total += *(arr + i);
    }
    return total;
}

bool reverseArraySafe(int32_t *arr, size_t size) {
    if (arr == NULL) {
        return false;
    }
    if (size < 2U) {
        return true;
    }
    size_t left = 0U;
    size_t right = size - 1U;
    while (left < right) {
        int32_t temp = arr[left];
        arr[left] = arr[right];
        arr[right] = temp;
        left++;
        right--;
    }
    return true;
}

size_t countAlphaChars(const char *str) {
    if (str == NULL) {
        return 0U;
    }
    size_t count = 0U;
    while (*str != '\0') {
        if (isalpha((unsigned char)*str)) {
            count++;
        }
        str++;
    }
    return count;
}

int main(void) {
    int32_t values[5] = {10, 20, 30, 40, 50};
    size_t count = sizeof(values) / sizeof(values[0]);

    printf("Sum of %zu elements: %" PRId64 "\n", count, sumArrayReadOnly(values, count));

    reverseArraySafe(values, count);
    printf("Reversed:");
    for (size_t i = 0U; i < count; i++) {
        printf(" %" PRId32, values[i]);
    }
    printf("\n");

    const char *label = "AVR-328P!";
    printf("Alpha count in \"%s\": %zu\n", label, countAlphaChars(label));

    return 0;
}
