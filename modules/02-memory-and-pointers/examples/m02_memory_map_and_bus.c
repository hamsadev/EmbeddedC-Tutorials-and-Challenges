#include <inttypes.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* .data: initialized global variable */
int32_t globalInitializedCounter = 100;

/* .bss: zero-initialized global variable */
int32_t globalZeroBuffer[4];

/* .rodata: read-only string literal */
const char *firmwareTag = "SENSOR-V1";

void duplicateBroken(int32_t copyValue) {
    copyValue = copyValue * 2;
    (void)copyValue; /* Modifies only the local Stack copy */
}

bool duplicateByPointer(int32_t *valuePtr) {
    if (valuePtr == NULL) {
        return false;
    }
    *valuePtr = (*valuePtr) * 2;
    return true;
}

int main(void) {
    int32_t localStackValue = 15;

    duplicateBroken(localStackValue);
    printf("After duplicateBroken (Pass by Value) : %" PRId32 "\n", localStackValue);

    if (duplicateByPointer(&localStackValue)) {
        printf("After duplicateByPointer (Pass Addr): %" PRId32 "\n", localStackValue);
    }

    int32_t samples[4] = {10, 20, 30, 40};
    const int32_t *firstPtr = &samples[0];
    const int32_t *lastPtr = &samples[3];
    ptrdiff_t elementDiff = lastPtr - firstPtr;

    printf("Firmware tag (.rodata): %s\n", firmwareTag);
    printf("Global .data=%d, .bss[0]=%d\n",
           (int)globalInitializedCounter, (int)globalZeroBuffer[0]);
    printf("Element distance (lastPtr - firstPtr): %td\n", elementDiff);

    return 0;
}
