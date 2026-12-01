#include "bit_ops.h"

#include <inttypes.h>
#include <stdio.h>

int main(void) {
    uint8_t simPortB = 0x00U;
    regSetBit8(&simPortB, 5U);
    regSetBit8(&simPortB, 2U);
    regToggleBit8(&simPortB, 2U);
    printf("AVR-style 8-bit reg PORTB=0x%02X (bit5=%u)\n",
           (unsigned int)simPortB, regIsBitSet8(simPortB, 5U) ? 1U : 0U);

    SensorConfig txCfg = {.channel = 5U, .gain = 2U, .mode = 3U, .enabled = true};
    uint16_t packedWord = 0U;
    packSensorConfig(&txCfg, &packedWord);

    SensorConfig rxCfg = {0};
    unpackSensorConfig(packedWord, &rxCfg);
    printf("Packed config=0x%04X -> ch=%u gain=%u mode=%u en=%u\n",
           (unsigned int)packedWord,
           (unsigned int)rxCfg.channel,
           (unsigned int)rxCfg.gain,
           (unsigned int)rxCfg.mode,
           rxCfg.enabled ? 1U : 0U);

    uint32_t stm32Odr = 0x000000A0UL; /* Pins 5 and 7 HIGH */
    /* Atomic BSRR: set pin 13 (1UL << 13), reset pin 5 (1UL << (5 + 16)) */
    stm32BsrrApply(&stm32Odr, (1UL << 13U) | (1UL << (5U + 16U)));
    printf("STM32 simulated ODR after BSRR=0x%08" PRIX32 "\n", stm32Odr);

    return 0;
}
