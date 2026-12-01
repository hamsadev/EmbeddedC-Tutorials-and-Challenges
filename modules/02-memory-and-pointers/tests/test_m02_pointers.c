#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

bool duplicateByPointer(int32_t *valuePtr) {
    if (valuePtr == NULL) {
        return false;
    }
    *valuePtr = (*valuePtr) * 2;
    return true;
}

bool reverseArray(int32_t *arr, size_t size) {
    if (arr == NULL) {
        return false;
    }
    if (size < 2U) {
        return true;
    }
    size_t left = 0U;
    size_t right = size - 1U;
    while (left < right) {
        int32_t tmp = arr[left];
        arr[left] = arr[right];
        arr[right] = tmp;
        left++;
        right--;
    }
    return true;
}

bool binarySearch(const int32_t *arr, size_t size, int32_t target, size_t *outIndex) {
    if (arr == NULL || outIndex == NULL || size == 0U) {
        return false;
    }
    size_t left = 0U;
    size_t right = size - 1U;
    while (left <= right) {
        size_t mid = left + (right - left) / 2U;
        if (arr[mid] == target) {
            *outIndex = mid;
            return true;
        }
        if (arr[mid] < target) {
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

int compareStrings(const char *str1, const char *str2) {
    if (str1 == NULL || str2 == NULL) {
        return 0;
    }
    while (*str1 != '\0' && (unsigned char)*str1 == (unsigned char)*str2) {
        str1++;
        str2++;
    }
    unsigned char c1 = (unsigned char)*str1;
    unsigned char c2 = (unsigned char)*str2;
    return (c1 > c2) - (c1 < c2);
}

bool safeStringCopy(char *dest, size_t destCapacity, const char *src) {
    if (dest == NULL || src == NULL || destCapacity == 0U) {
        return false;
    }
    size_t i = 0U;
    while (src[i] != '\0') {
        if (i + 1U >= destCapacity) {
            dest[i] = '\0';
            return false;
        }
        dest[i] = src[i];
        i++;
    }
    dest[i] = '\0';
    return true;
}

int main(void) {
    int32_t x = 21;
    assert(duplicateByPointer(&x) && x == 42);
    assert(duplicateByPointer(NULL) == false);

    int32_t emptyCheck = 0;
    assert(reverseArray(&emptyCheck, 0U) == true);
    assert(reverseArray(NULL, 3U) == false);

    int32_t arr[4] = {10, 20, 30, 40};
    assert(reverseArray(arr, 4U));
    assert(arr[0] == 40 && arr[1] == 30 && arr[2] == 20 && arr[3] == 10);

    int32_t sorted[5] = {5, 10, 15, 20, 25};
    size_t idx = 99U;
    assert(binarySearch(sorted, 0U, 5, &idx) == false);
    assert(binarySearch(sorted, 5U, 1, &idx) == false); /* Tests mid == 0 guard */
    assert(binarySearch(sorted, 5U, 5, &idx) && idx == 0U);
    assert(binarySearch(sorted, 5U, 25, &idx) && idx == 4U);

    assert(compareStrings("abc", "abd") < 0);
    assert(compareStrings("abc", "abc") == 0);
    assert(compareStrings("\x80", "a") > 0); /* Unsigned char comparison */

    char buf[5];
    assert(safeStringCopy(buf, sizeof(buf), "AVR") == true);
    assert(compareStrings(buf, "AVR") == 0);
    assert(safeStringCopy(buf, sizeof(buf), "ATmega328P") == false);
    assert(buf[4] == '\0');

    printf("Module 02 pointer tests passed.\n");
    return 0;
}
