#include "key_pool.h"

/* Internal-Pool Multi-Instance storage hidden inside .c via static */
typedef struct {
    HalGpioPin gpio;
    KeyPullMode pullMode;
    uint8_t shiftState; /* Only lower 2 bits used */
} PooledKey;

static PooledKey keyPool[KEY_POOL_CAPACITY];
static size_t activeKeyCount = 0U;

/* Lookup table in static const (Flash on STM32; PROGMEM-ready pattern on AVR) */
static const HalPinDir pullModeToHalDir[2] = {
    HAL_DIR_INPUT_PULLUP, /* KEY_PULL_UP */
    HAL_DIR_INPUT         /* KEY_PULL_DOWN */
};

static const char *const stateNames[4] = {
    "RELEASED(00)",
    "PRESSING(01)",
    "RELEASING(10)",
    "PRESSED(11)"
};

void keyPoolReset(void) {
    for (size_t i = 0U; i < KEY_POOL_CAPACITY; i++) {
        keyPool[i].shiftState = 0U;
    }
    activeKeyCount = 0U;
}

bool keyPoolAdd(HalGpioPin gpio, KeyPullMode pullMode, size_t *outIndex) {
    if (outIndex == NULL || activeKeyCount >= KEY_POOL_CAPACITY) {
        return false;
    }
    if ((uint8_t)pullMode > (uint8_t)KEY_PULL_DOWN) {
        return false;
    }
    if (!halGpioInit(gpio, pullModeToHalDir[pullMode])) {
        return false;
    }
    size_t idx = activeKeyCount;
    keyPool[idx].gpio = gpio;
    keyPool[idx].pullMode = pullMode;
    keyPool[idx].shiftState = 0U;
    activeKeyCount++;
    *outIndex = idx;
    return true;
}

KeyBitState keyPoolSample(size_t keyIndex) {
    if (keyIndex >= activeKeyCount) {
        return KEY_BIT_RELEASED;
    }
    HalPinState pinLevel = halGpioRead(keyPool[keyIndex].gpio);
    uint8_t activeBit = 0U;
    if (keyPool[keyIndex].pullMode == KEY_PULL_UP) {
        activeBit = (pinLevel == HAL_PIN_LOW) ? 1U : 0U;
    } else {
        activeBit = (pinLevel == HAL_PIN_HIGH) ? 1U : 0U;
    }

    /* Core 2-bit shift pattern: tracks level AND both edges in 2 bits */
    keyPool[keyIndex].shiftState =
        (uint8_t)((((unsigned int)keyPool[keyIndex].shiftState << 1U) | activeBit) & 0x03U);

    return (KeyBitState)keyPool[keyIndex].shiftState;
}

KeyBitState keyPoolGetState(size_t keyIndex) {
    if (keyIndex >= activeKeyCount) {
        return KEY_BIT_RELEASED;
    }
    return (KeyBitState)keyPool[keyIndex].shiftState;
}

size_t keyPoolCount(void) {
    return activeKeyCount;
}

const char *keyBitStateName(KeyBitState state) {
    if ((uint8_t)state > 3U) {
        return "UNKNOWN";
    }
    return stateNames[state];
}
