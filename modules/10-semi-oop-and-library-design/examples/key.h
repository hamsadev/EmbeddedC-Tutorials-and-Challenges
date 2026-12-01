#ifndef KEY_H
#define KEY_H

#include "hal_gpio.h"

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    KEY_EVENT_NONE = 0,
    KEY_EVENT_PRESS,
    KEY_EVENT_LONG_PRESS,
    KEY_EVENT_RELEASE
} KeyEvent;

typedef enum {
    KEY_STATE_IDLE = 0,
    KEY_STATE_DEBOUNCE_PRESS,
    KEY_STATE_PRESSED,
    KEY_STATE_LONG_SENT,
    KEY_STATE_DEBOUNCE_RELEASE
} KeyState;

typedef struct {
    HalGpioPin gpio;
    bool activeLow;
    uint16_t debounceMs;
    uint16_t longPressMs;
    uint16_t timerMs;
    KeyState state;
    bool initialized;
} Key;

bool keyInit(Key *key, HalGpioPin gpio, bool activeLow, uint16_t debounceMs, uint16_t longPressMs);
KeyEvent keyProcess(Key *key, uint16_t elapsedMs);

#endif /* KEY_H */
