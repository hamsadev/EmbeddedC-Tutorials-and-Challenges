#include "../examples/hal_gpio_win.h"
#include "../examples/key.h"
#include "../examples/led.h"

#include <assert.h>
#include <stdio.h>

int main(void) {
    halGpioWinResetAll();

    /* NULL pointer safety checks */
    assert(ledInit(NULL, (HalGpioPin){HAL_PORT_B, 5U}, false) == false);
    assert(ledOn(NULL) == false);
    assert(ledToggle(NULL) == false);
    assert(ledIsOn(NULL) == false);
    assert(keyInit(NULL, (HalGpioPin){HAL_PORT_D, 2U}, true, 20U, 200U) == false);
    assert(keyProcess(NULL, 10U) == KEY_EVENT_NONE);

    /* Invalid pin checks */
    Led badLed;
    assert(ledInit(&badLed, (HalGpioPin){HAL_PORT_B, 8U}, false) == false);

    /* Active-low LED test */
    Led activeLowLed;
    HalGpioPin ledPin = {HAL_PORT_B, 4U};
    assert(ledInit(&activeLowLed, ledPin, true));
    assert(halGpioWinInspectOutput(ledPin) == HAL_PIN_HIGH); /* OFF when active-low */
    assert(ledOn(&activeLowLed));
    assert(ledIsOn(&activeLowLed) == true);
    assert(halGpioWinInspectOutput(ledPin) == HAL_PIN_LOW);
    assert(ledOff(&activeLowLed));
    assert(halGpioWinInspectOutput(ledPin) == HAL_PIN_HIGH);

    /* Non-blocking Key debounce + long press + release test */
    Key btn;
    HalGpioPin btnPin = {HAL_PORT_D, 2U};
    assert(keyInit(&btn, btnPin, true, 30U, 100U));

    /* Bounce shorter than 30ms must NOT fire PRESS */
    halGpioWinSetExternalInput(btnPin, HAL_PIN_LOW);
    assert(keyProcess(&btn, 10U) == KEY_EVENT_NONE);
    assert(keyProcess(&btn, 10U) == KEY_EVENT_NONE);
    halGpioWinSetExternalInput(btnPin, HAL_PIN_HIGH);
    assert(keyProcess(&btn, 10U) == KEY_EVENT_NONE);

    /* Stable press >= 30ms fires PRESS */
    halGpioWinSetExternalInput(btnPin, HAL_PIN_LOW);
    assert(keyProcess(&btn, 10U) == KEY_EVENT_NONE);
    assert(keyProcess(&btn, 10U) == KEY_EVENT_NONE);
    assert(keyProcess(&btn, 10U) == KEY_EVENT_NONE);
    assert(keyProcess(&btn, 10U) == KEY_EVENT_PRESS);

    /* Hold >= 100ms fires LONG_PRESS once */
    for (int t = 0; t < 9; t++) {
        assert(keyProcess(&btn, 10U) == KEY_EVENT_NONE);
    }
    assert(keyProcess(&btn, 10U) == KEY_EVENT_LONG_PRESS);
    assert(keyProcess(&btn, 10U) == KEY_EVENT_NONE); /* Should not repeat */

    /* Stable release >= 30ms fires RELEASE */
    halGpioWinSetExternalInput(btnPin, HAL_PIN_HIGH);
    assert(keyProcess(&btn, 10U) == KEY_EVENT_NONE);
    assert(keyProcess(&btn, 10U) == KEY_EVENT_NONE);
    assert(keyProcess(&btn, 10U) == KEY_EVENT_NONE);
    assert(keyProcess(&btn, 10U) == KEY_EVENT_RELEASE);

    printf("Module 07 HAL, LED & Key tests passed.\n");
    return 0;
}
