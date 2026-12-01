#include "../examples/bit_ops.h"

#include <assert.h>
#include <stdio.h>

int main(void) {
    /* 1. 8-bit register operations & bounds */
    uint8_t reg = 0x00U;
    assert(regSetBit8(NULL, 0U) == false);
    assert(regSetBit8(&reg, 8U) == false);
    assert(regSetBit8(&reg, 0U));
    assert(regSetBit8(&reg, 7U));
    assert(reg == 0x81U);
    assert(regIsBitSet8(reg, 7U) == true);
    assert(regIsBitSet8(reg, 8U) == false);

    assert(regToggleBit8(&reg, 0U));
    assert(reg == 0x80U);
    assert(regClearBit8(&reg, 7U));
    assert(reg == 0x00U);

    /* 2. Portable bitmask packing vs unsafe bit-fields */
    SensorConfig badCfg = {.channel = 16U, .gain = 0U, .mode = 0U, .enabled = false};
    uint16_t word = 0U;
    assert(packSensorConfig(&badCfg, &word) == false);
    assert(packSensorConfig(NULL, &word) == false);

    SensorConfig maxCfg = {.channel = 15U, .gain = 3U, .mode = 7U, .enabled = true};
    assert(packSensorConfig(&maxCfg, &word));
    assert(word == 0x03FFU);

    SensorConfig decoded = {0};
    assert(unpackSensorConfig(word, &decoded));
    assert(decoded.channel == 15U);
    assert(decoded.gain == 3U);
    assert(decoded.mode == 7U);
    assert(decoded.enabled == true);

    /* 3. STM32 BSRR atomic set/reset behavior */
    uint32_t odr = 0x0000FFFFUL;
    assert(stm32BsrrApply(NULL, 0U) == false);
    /* Reset pin 0 and pin 15, keep others untouched */
    assert(stm32BsrrApply(&odr, (1UL << 16U) | (1UL << 31U)));
    assert(odr == 0x00007FFEUL);
    /* Set pin 0 while also requesting reset on pin 0 -> Set wins per STM32 RM */
    assert(stm32BsrrApply(&odr, (1UL << 0U) | (1UL << 16U)));
    assert((odr & 1UL) == 1UL);

    printf("Module 05 bitwise & register tests passed.\n");
    return 0;
}
