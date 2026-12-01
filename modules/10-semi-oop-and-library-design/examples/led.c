#include "led.h"

#include <stddef.h>

static HalPinState mapLogicToPin(bool turnOn, bool activeLow) {
    bool pinHigh = activeLow ? !turnOn : turnOn;
    return pinHigh ? HAL_PIN_HIGH : HAL_PIN_LOW;
}

bool ledInit(Led *led, HalGpioPin gpio, bool activeLow) {
    if (led == NULL) {
        return false;
    }
    if (!halGpioInit(gpio, HAL_DIR_OUTPUT)) {
        return false;
    }
    led->gpio = gpio;
    led->activeLow = activeLow;
    led->isOn = false;
    led->initialized = true;
    return halGpioWrite(led->gpio, mapLogicToPin(false, led->activeLow));
}

bool ledOn(Led *led) {
    if (led == NULL || !led->initialized) {
        return false;
    }
    led->isOn = true;
    return halGpioWrite(led->gpio, mapLogicToPin(true, led->activeLow));
}

bool ledOff(Led *led) {
    if (led == NULL || !led->initialized) {
        return false;
    }
    led->isOn = false;
    return halGpioWrite(led->gpio, mapLogicToPin(false, led->activeLow));
}

bool ledToggle(Led *led) {
    if (led == NULL || !led->initialized) {
        return false;
    }
    led->isOn = !led->isOn;
    return halGpioWrite(led->gpio, mapLogicToPin(led->isOn, led->activeLow));
}

bool ledIsOn(const Led *led) {
    if (led == NULL || !led->initialized) {
        return false;
    }
    return led->isOn;
}
