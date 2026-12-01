#include "hal_gpio_win.h"
#include "key.h"
#include "key_pool.h"
#include "led.h"

#include <stdio.h>

int main(void) {
    halGpioWinResetAll();

    /* 1. External Multi-Instance (Caller owns Led & Key structs) */
    Led statusLed;
    Key button;
    HalGpioPin ledPin = {.port = HAL_PORT_B, .pinNumber = 5U};
    HalGpioPin btnPin = {.port = HAL_PORT_D, .pinNumber = 2U};

    ledInit(&statusLed, ledPin, false);
    keyInit(&button, btnPin, true, 30U, 300U);

    for (uint8_t tick = 0U; tick < 12U; tick++) {
        if (tick == 4U) {
            halGpioWinSetExternalInput(btnPin, HAL_PIN_LOW);
        } else if (tick == 8U) {
            halGpioWinSetExternalInput(btnPin, HAL_PIN_HIGH);
        }
        KeyEvent ev = keyProcess(&button, 10U);
        if (ev == KEY_EVENT_PRESS) {
            ledToggle(&statusLed);
            printf("External Key PRESS   -> LED=%s\n", ledIsOn(&statusLed) ? "ON" : "OFF");
        } else if (ev == KEY_EVENT_RELEASE) {
            printf("External Key RELEASE -> LED=%s\n", ledIsOn(&statusLed) ? "ON" : "OFF");
        }
    }

    /* 2. Internal-Pool Multi-Instance (keyPoolAdd + 2-bit shift edge/level pattern) */
    keyPoolReset();
    HalGpioPin poolPin = {.port = HAL_PORT_C, .pinNumber = 0U};
    size_t modeKeyIdx = 0U;
    keyPoolAdd(poolPin, KEY_PULL_UP, &modeKeyIdx);

    const HalPinState wave[4] = {HAL_PIN_LOW, HAL_PIN_LOW, HAL_PIN_HIGH, HAL_PIN_HIGH};
    for (size_t i = 0U; i < 4U; i++) {
        halGpioWinSetExternalInput(poolPin, wave[i]);
        KeyBitState st = keyPoolSample(modeKeyIdx);
        printf("2-bit Pooled Key[%zu] sample %zu -> %s\n",
               modeKeyIdx, i, keyBitStateName(st));
    }

    return 0;
}
