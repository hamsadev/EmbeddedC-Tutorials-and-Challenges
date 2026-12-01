#ifndef LED_H
#define LED_H

#include "hal_gpio.h"

#include <stdbool.h>

typedef struct {
    HalGpioPin gpio;
    bool activeLow;
    bool isOn;
    bool initialized;
} Led;

bool ledInit(Led *led, HalGpioPin gpio, bool activeLow);
bool ledOn(Led *led);
bool ledOff(Led *led);
bool ledToggle(Led *led);
bool ledIsOn(const Led *led);

#endif /* LED_H */
