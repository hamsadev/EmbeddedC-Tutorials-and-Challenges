#include "../examples/hal_gpio_win.h"
#include "../examples/key.h"
#include "../examples/key_pool.h"
#include "../examples/led.h"

#include <assert.h>
#include <stdio.h>

int main(void) {
    halGpioWinResetAll();

    /* 1. External Multi-Instance Led & Key tests */
    assert(ledInit(NULL, (HalGpioPin){HAL_PORT_B, 5U}, false) == false);
    assert(ledOn(NULL) == false);
    assert(keyInit(NULL, (HalGpioPin){HAL_PORT_D, 2U}, true, 20U, 200U) == false);
    assert(keyProcess(NULL, 10U) == KEY_EVENT_NONE);

    Led activeLowLed;
    HalGpioPin ledPin = {HAL_PORT_B, 4U};
    assert(ledInit(&activeLowLed, ledPin, true));
    assert(halGpioWinInspectOutput(ledPin) == HAL_PIN_HIGH);
    assert(ledOn(&activeLowLed) && ledIsOn(&activeLowLed));
    assert(halGpioWinInspectOutput(ledPin) == HAL_PIN_LOW);
    assert(ledOff(&activeLowLed) && !ledIsOn(&activeLowLed));

    Key btn;
    HalGpioPin btnPin = {HAL_PORT_D, 2U};
    assert(keyInit(&btn, btnPin, true, 30U, 100U));
    halGpioWinSetExternalInput(btnPin, HAL_PIN_LOW);
    assert(keyProcess(&btn, 10U) == KEY_EVENT_NONE);
    assert(keyProcess(&btn, 10U) == KEY_EVENT_NONE);
    assert(keyProcess(&btn, 10U) == KEY_EVENT_NONE);
    assert(keyProcess(&btn, 10U) == KEY_EVENT_PRESS);
    for (int t = 0; t < 9; t++) {
        assert(keyProcess(&btn, 10U) == KEY_EVENT_NONE);
    }
    assert(keyProcess(&btn, 10U) == KEY_EVENT_LONG_PRESS);
    halGpioWinSetExternalInput(btnPin, HAL_PIN_HIGH);
    assert(keyProcess(&btn, 10U) == KEY_EVENT_NONE);
    assert(keyProcess(&btn, 10U) == KEY_EVENT_NONE);
    assert(keyProcess(&btn, 10U) == KEY_EVENT_NONE);
    assert(keyProcess(&btn, 10U) == KEY_EVENT_RELEASE);

    /* 2. Internal-Pool Multi-Instance & 2-bit shift pattern tests */
    keyPoolReset();
    size_t idx = 0U;
    assert(keyPoolAdd((HalGpioPin){HAL_PORT_C, 0U}, KEY_PULL_UP, NULL) == false);
    for (uint8_t p = 0U; p < KEY_POOL_CAPACITY; p++) {
        assert(keyPoolAdd((HalGpioPin){HAL_PORT_C, p}, KEY_PULL_UP, &idx));
        assert(idx == p);
    }
    assert(keyPoolCount() == KEY_POOL_CAPACITY);
    assert(keyPoolAdd((HalGpioPin){HAL_PORT_C, 5U}, KEY_PULL_UP, &idx) == false);

    HalGpioPin k0 = {HAL_PORT_C, 0U};
    halGpioWinSetExternalInput(k0, HAL_PIN_HIGH);
    assert(keyPoolSample(0U) == KEY_BIT_RELEASED); /* 00 */
    halGpioWinSetExternalInput(k0, HAL_PIN_LOW);
    assert(keyPoolSample(0U) == KEY_BIT_PRESSING); /* 01 */
    assert(keyPoolSample(0U) == KEY_BIT_PRESSED);  /* 11 */
    halGpioWinSetExternalInput(k0, HAL_PIN_HIGH);
    assert(keyPoolSample(0U) == KEY_BIT_RELEASING); /* 10 */
    assert(keyPoolGetState(0U) == KEY_BIT_RELEASING);
    assert(keyPoolSample(0U) == KEY_BIT_RELEASED);  /* 00 */

    printf("Module 10 Semi-OOP & library design tests passed.\n");
    return 0;
}
