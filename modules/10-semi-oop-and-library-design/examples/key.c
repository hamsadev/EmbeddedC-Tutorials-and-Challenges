#include "key.h"

#include <stddef.h>

static bool isRawPressed(const Key *key) {
    HalPinState raw = halGpioRead(key->gpio);
    return key->activeLow ? (raw == HAL_PIN_LOW) : (raw == HAL_PIN_HIGH);
}

bool keyInit(Key *key, HalGpioPin gpio, bool activeLow, uint16_t debounceMs, uint16_t longPressMs) {
    if (key == NULL || debounceMs == 0U || longPressMs <= debounceMs) {
        return false;
    }
    HalPinDir dir = activeLow ? HAL_DIR_INPUT_PULLUP : HAL_DIR_INPUT;
    if (!halGpioInit(gpio, dir)) {
        return false;
    }
    key->gpio = gpio;
    key->activeLow = activeLow;
    key->debounceMs = debounceMs;
    key->longPressMs = longPressMs;
    key->timerMs = 0U;
    key->state = KEY_STATE_IDLE;
    key->initialized = true;
    return true;
}

KeyEvent keyProcess(Key *key, uint16_t elapsedMs) {
    if (key == NULL || !key->initialized) {
        return KEY_EVENT_NONE;
    }

    bool pressed = isRawPressed(key);

    switch (key->state) {
        case KEY_STATE_IDLE:
            if (pressed) {
                key->timerMs = 0U;
                key->state = KEY_STATE_DEBOUNCE_PRESS;
            }
            break;

        case KEY_STATE_DEBOUNCE_PRESS:
            if (!pressed) {
                key->state = KEY_STATE_IDLE;
                key->timerMs = 0U;
            } else {
                key->timerMs = (uint16_t)(key->timerMs + elapsedMs);
                if (key->timerMs >= key->debounceMs) {
                    key->state = KEY_STATE_PRESSED;
                    key->timerMs = 0U;
                    return KEY_EVENT_PRESS;
                }
            }
            break;

        case KEY_STATE_PRESSED:
            if (!pressed) {
                key->timerMs = 0U;
                key->state = KEY_STATE_DEBOUNCE_RELEASE;
            } else {
                key->timerMs = (uint16_t)(key->timerMs + elapsedMs);
                if (key->timerMs >= key->longPressMs) {
                    key->state = KEY_STATE_LONG_SENT;
                    return KEY_EVENT_LONG_PRESS;
                }
            }
            break;

        case KEY_STATE_LONG_SENT:
            if (!pressed) {
                key->timerMs = 0U;
                key->state = KEY_STATE_DEBOUNCE_RELEASE;
            }
            break;

        case KEY_STATE_DEBOUNCE_RELEASE:
            if (pressed) {
                key->state = KEY_STATE_PRESSED;
            } else {
                key->timerMs = (uint16_t)(key->timerMs + elapsedMs);
                if (key->timerMs >= key->debounceMs) {
                    key->state = KEY_STATE_IDLE;
                    key->timerMs = 0U;
                    return KEY_EVENT_RELEASE;
                }
            }
            break;

        default:
            key->state = KEY_STATE_IDLE;
            key->timerMs = 0U;
            break;
    }

    return KEY_EVENT_NONE;
}
