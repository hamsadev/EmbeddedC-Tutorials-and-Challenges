#include "bit_ops.h"

#include <stddef.h>

/* Bit layout inside 16-bit packed word:
 * [3:0]   channel (4 bits)
 * [5:4]   gain    (2 bits)
 * [8:6]   mode    (3 bits)
 * [9]     enabled (1 bit)
 */
#define CFG_CHANNEL_SHIFT 0U
#define CFG_CHANNEL_MASK  0x000FU
#define CFG_GAIN_SHIFT    4U
#define CFG_GAIN_MASK     0x0003U
#define CFG_MODE_SHIFT    6U
#define CFG_MODE_MASK     0x0007U
#define CFG_ENABLE_SHIFT  9U
#define CFG_ENABLE_MASK   0x0001U

bool regSetBit8(uint8_t *reg, uint8_t bit) {
    if (reg == NULL || bit >= 8U) {
        return false;
    }
    *reg |= (uint8_t)(1U << bit);
    return true;
}

bool regClearBit8(uint8_t *reg, uint8_t bit) {
    if (reg == NULL || bit >= 8U) {
        return false;
    }
    *reg &= (uint8_t)(~(uint8_t)(1U << bit));
    return true;
}

bool regToggleBit8(uint8_t *reg, uint8_t bit) {
    if (reg == NULL || bit >= 8U) {
        return false;
    }
    *reg ^= (uint8_t)(1U << bit);
    return true;
}

bool regIsBitSet8(uint8_t reg, uint8_t bit) {
    if (bit >= 8U) {
        return false;
    }
    return (reg & (uint8_t)(1U << bit)) != 0U;
}

bool packSensorConfig(const SensorConfig *cfg, uint16_t *outWord) {
    if (cfg == NULL || outWord == NULL) {
        return false;
    }
    if (cfg->channel > 15U || cfg->gain > 3U || cfg->mode > 7U) {
        return false;
    }
    uint16_t packed = 0U;
    packed = (uint16_t)(packed | (((unsigned int)cfg->channel & CFG_CHANNEL_MASK) << CFG_CHANNEL_SHIFT));
    packed = (uint16_t)(packed | (((unsigned int)cfg->gain & CFG_GAIN_MASK) << CFG_GAIN_SHIFT));
    packed = (uint16_t)(packed | (((unsigned int)cfg->mode & CFG_MODE_MASK) << CFG_MODE_SHIFT));
    if (cfg->enabled) {
        packed = (uint16_t)(packed | (CFG_ENABLE_MASK << CFG_ENABLE_SHIFT));
    }
    *outWord = packed;
    return true;
}

bool unpackSensorConfig(uint16_t word, SensorConfig *outCfg) {
    if (outCfg == NULL) {
        return false;
    }
    unsigned int w = (unsigned int)word;
    outCfg->channel = (uint8_t)((w >> CFG_CHANNEL_SHIFT) & CFG_CHANNEL_MASK);
    outCfg->gain = (uint8_t)((w >> CFG_GAIN_SHIFT) & CFG_GAIN_MASK);
    outCfg->mode = (uint8_t)((w >> CFG_MODE_SHIFT) & CFG_MODE_MASK);
    outCfg->enabled = ((w >> CFG_ENABLE_SHIFT) & CFG_ENABLE_MASK) != 0U;
    return true;
}

bool stm32BsrrApply(uint32_t *odrReg, uint32_t bsrrValue) {
    if (odrReg == NULL) {
        return false;
    }
    /* Upper 16 bits [31:16] reset ODR bits; lower 16 bits [15:0] set ODR bits (Set wins on collision) */
    uint32_t resetMask = (bsrrValue >> 16U) & UINT32_C(0xFFFF);
    uint32_t setMask = bsrrValue & UINT32_C(0xFFFF);
    *odrReg = (*odrReg & ~resetMask) | setMask;
    return true;
}
