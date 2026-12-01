#include "bit_macros.h"
#include "counter_module.h"

#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* Simulated memory-mapped register using volatile */
static volatile uint8_t simPortB = 0x00U;
static const volatile uint8_t simStatusReg = 0x05U;

int main(void) {
    uint32_t opsCount = 0U;
    bool enableLed = true;

    /* Safely works inside if/else because of do { ... } while (0) */
    if (enableLed)
        REG_SET_AND_COUNT(simPortB, 5U, opsCount);
    else
        REG_CLEAR_BIT(simPortB, 5U);

    printf("Module v%" PRIu8 ": simPortB=0x%02X, opsCount=%" PRIu32 "\n",
           MODULE_VERSION_MAJOR, (unsigned int)simPortB, opsCount);

    /* Reading read-only volatile hardware status */
    uint8_t statusSnap = simStatusReg;
    printf("const volatile status snapshot: 0x%02X\n", (unsigned int)statusSnap);

    /* static inline evaluates side effects exactly once */
    int32_t probeA = 10;
    int32_t probeB = 14;
    int32_t peak = maxInt32(++probeA, ++probeB);
    printf("static inline max=%" PRId32 " (probeA=%" PRId32 ", probeB=%" PRId32 ")\n",
           peak, probeA, probeB);

    counterIncrement();
    counterIncrement();
    printf("Module static counter=%" PRIu32 ", seq1=%" PRIu32 ", seq2=%" PRIu32 "\n",
           counterGetValue(), nextSequenceId(), nextSequenceId());

    return 0;
}
