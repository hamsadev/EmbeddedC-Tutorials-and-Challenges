#include "hal_gpio_win.h"
#include "key.h"
#include "led.h"

#include <stdio.h>

static const char *eventToString(KeyEvent ev) {
    switch (ev) {
        case KEY_EVENT_PRESS:
            return "PRESS";
        case KEY_EVENT_LONG_PRESS:
            return "LONG_PRESS";
        case KEY_EVENT_RELEASE:
            return "RELEASE";
        default:
            return "NONE";
    }
}

int main(void) {
    halGpioWinResetAll();

    HalGpioPin ledPin = {.port = HAL_PORT_B, .pinNumber = 5U};
    HalGpioPin btnPin = {.port = HAL_PORT_D, .pinNumber = 2U};

    Led statusLed;
    Key userButton;
    ledInit(&statusLed, ledPin, false);
    keyInit(&userButton, btnPin, true, 30U, 300U);

    /* Simulated timeline: bounce -> stable press -> hold -> release */
    const HalPinState rawTimeline[] = {
        HAL_PIN_HIGH, /* t=10ms: idle */
        HAL_PIN_LOW,  /* t=20ms: bounce start */
        HAL_PIN_HIGH, /* t=30ms: bounce glitch (must NOT trigger!) */
        HAL_PIN_LOW,  /* t=40ms: real press start */
        HAL_PIN_LOW,  /* t=50ms */
        HAL_PIN_LOW,  /* t=60ms */
        HAL_PIN_LOW,  /* t=70ms -> debounced PRESS */
        HAL_PIN_HIGH, /* t=80ms: release start */
        HAL_PIN_HIGH, /* t=90ms */
        HAL_PIN_HIGH, /* t=100ms */
        HAL_PIN_HIGH  /* t=110ms -> debounced RELEASE */
    };

    for (size_t i = 0U; i < sizeof(rawTimeline) / sizeof(rawTimeline[0]); i++) {
        halGpioWinSetExternalInput(btnPin, rawTimeline[i]);
        KeyEvent ev = keyProcess(&userButton, 10U);
        if (ev == KEY_EVENT_PRESS) {
            ledToggle(&statusLed);
        }
        if (ev != KEY_EVENT_NONE) {
            printf("Tick %2zu (t=%3zu ms): Key=%s | LED=%s\n",
                   i + 1U, (i + 1U) * 10U,
                   eventToString(ev),
                   ledIsOn(&statusLed) ? "ON" : "OFF");
        }
    }

    return 0;
}
