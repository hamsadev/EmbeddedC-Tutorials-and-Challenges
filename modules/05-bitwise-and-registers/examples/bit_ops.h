#ifndef BIT_OPS_H
#define BIT_OPS_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint8_t channel; /* 0..15 (4 bits) */
    uint8_t gain;    /* 0..3  (2 bits) */
    uint8_t mode;    /* 0..7  (3 bits) */
    bool enabled;    /* 0..1  (1 bit)  */
} SensorConfig;

bool regSetBit8(uint8_t *reg, uint8_t bit);
bool regClearBit8(uint8_t *reg, uint8_t bit);
bool regToggleBit8(uint8_t *reg, uint8_t bit);
bool regIsBitSet8(uint8_t reg, uint8_t bit);

bool packSensorConfig(const SensorConfig *cfg, uint16_t *outWord);
bool unpackSensorConfig(uint16_t word, SensorConfig *outCfg);

bool stm32BsrrApply(uint32_t *odrReg, uint32_t bsrrValue);

#endif /* BIT_OPS_H */
