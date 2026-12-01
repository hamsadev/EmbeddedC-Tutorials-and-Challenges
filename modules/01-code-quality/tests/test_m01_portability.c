#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define SAFE_VOLTAGE_MIN 3000U
#define SAFE_VOLTAGE_MAX 5500U

bool isSupplyVoltageSafe(uint16_t millivolts) {
    return (millivolts >= SAFE_VOLTAGE_MIN) && (millivolts <= SAFE_VOLTAGE_MAX);
}

int32_t computeSafeProduct(int16_t factorA, int16_t factorB) {
    return (int32_t)factorA * (int32_t)factorB;
}

uint8_t clampPercentage(int16_t rawPercent) {
    if (rawPercent < 0) {
        return 0U;
    }
    if (rawPercent > 100) {
        return 100U;
    }
    return (uint8_t)rawPercent;
}

int main(void) {
    assert(sizeof(uint8_t) == 1U);
    assert(sizeof(uint16_t) == 2U);
    assert(sizeof(int32_t) == 4U);

    assert(isSupplyVoltageSafe(3300U) == true);
    assert(isSupplyVoltageSafe(2999U) == false);
    assert(isSupplyVoltageSafe(5501U) == false);

    assert(computeSafeProduct(300, 300) == 90000);
    assert(computeSafeProduct(-200, 250) == -50000);

    assert(clampPercentage(-15) == 0U);
    assert(clampPercentage(150) == 100U);
    assert(clampPercentage(42) == 42U);

    printf("Module 01 portability tests passed.\n");
    return 0;
}
