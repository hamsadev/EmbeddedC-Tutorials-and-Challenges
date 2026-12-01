#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* Demonstrates why assuming `int` is always 32-bit fails on AVR (where int is 16-bit). */
int32_t accumulateEnergyMillijoules(uint16_t voltageMv, uint16_t currentMa, uint16_t seconds) {
    /* Explicit 32-bit intermediate prevents 16-bit overflow on AVR */
    return (int32_t)voltageMv * (int32_t)currentMa / 1000 * (int32_t)seconds;
}

int main(void) {
    /* On AVR, plain `int` is 16-bit (max 32767). Simulating 16-bit sensor accumulation: */
    int16_t avrLikeSum = 30000;
    uint16_t sampleDelta = 5000U;

    /* Unsafe 16-bit accumulation wraps around if stored into int16_t */
    int16_t wrapped16 = (int16_t)((uint16_t)avrLikeSum + sampleDelta);

    /* Safe portable 32-bit fixed-width accumulation */
    int32_t safeSum = (int32_t)avrLikeSum + (int32_t)sampleDelta;

    int32_t energyMj = accumulateEnergyMillijoules(5000U, 250U, 60U);

    printf("sizeof(uint8_t)=%zu, sizeof(uint16_t)=%zu, sizeof(int32_t)=%zu\n",
           sizeof(uint8_t), sizeof(uint16_t), sizeof(int32_t));
    printf("16-bit wraparound result : %" PRId16 "\n", wrapped16);
    printf("32-bit fixed-width result: %" PRId32 "\n", safeSum);
    printf("Accumulated energy (mJ)  : %" PRId32 "\n", energyMj);

    return 0;
}
