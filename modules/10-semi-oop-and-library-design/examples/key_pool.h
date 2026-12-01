#ifndef KEY_POOL_H
#define KEY_POOL_H

#include "hal_gpio.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define KEY_POOL_CAPACITY 4U

/* 2-bit shift-register edge/level state: ((state << 1) | pressedBit) & 0x03 */
typedef enum {
    KEY_BIT_RELEASED  = 0U, /* 0b00: steady released */
    KEY_BIT_PRESSING  = 1U, /* 0b01: falling/press edge */
    KEY_BIT_RELEASING = 2U, /* 0b10: release edge */
    KEY_BIT_PRESSED   = 3U  /* 0b11: steady pressed */
} KeyBitState;

typedef enum {
    KEY_PULL_UP = 0,
    KEY_PULL_DOWN
} KeyPullMode;

void keyPoolReset(void);
bool keyPoolAdd(HalGpioPin gpio, KeyPullMode pullMode, size_t *outIndex);
KeyBitState keyPoolSample(size_t keyIndex);
KeyBitState keyPoolGetState(size_t keyIndex);
size_t keyPoolCount(void);
const char *keyBitStateName(KeyBitState state);

#endif /* KEY_POOL_H */
