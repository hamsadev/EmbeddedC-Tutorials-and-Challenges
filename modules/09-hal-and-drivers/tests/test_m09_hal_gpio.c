#include "../examples/hal_gpio_win.h"

#include <assert.h>
#include <stdio.h>

int main(void) {
    halGpioWinResetAll();

    /* Invalid port & pin bounds */
    assert(halGpioInit((HalGpioPin){HAL_PORT_COUNT, 0U}, HAL_DIR_OUTPUT) == false);
    assert(halGpioInit((HalGpioPin){HAL_PORT_B, 8U}, HAL_DIR_OUTPUT) == false);
    assert(halGpioWrite((HalGpioPin){HAL_PORT_B, 8U}, HAL_PIN_HIGH) == false);
    assert(halGpioToggle((HalGpioPin){HAL_PORT_C, 8U}) == false);
    assert(halGpioRead((HalGpioPin){HAL_PORT_D, 8U}) == HAL_PIN_LOW);

    /* Output write & toggle isolation */
    HalGpioPin pb5 = {HAL_PORT_B, 5U};
    HalGpioPin pb4 = {HAL_PORT_B, 4U};
    assert(halGpioInit(pb5, HAL_DIR_OUTPUT));
    assert(halGpioInit(pb4, HAL_DIR_OUTPUT));

    assert(halGpioWrite(pb5, HAL_PIN_HIGH));
    assert(halGpioWinInspectOutput(pb5) == HAL_PIN_HIGH);
    assert(halGpioWinInspectOutput(pb4) == HAL_PIN_LOW);

    assert(halGpioToggle(pb5));
    assert(halGpioWinInspectOutput(pb5) == HAL_PIN_LOW);

    /* Input pull-up & external input stimulus */
    HalGpioPin pd2 = {HAL_PORT_D, 2U};
    assert(halGpioInit(pd2, HAL_DIR_INPUT_PULLUP));
    assert(halGpioRead(pd2) == HAL_PIN_HIGH);
    assert(halGpioWinSetExternalInput(pd2, HAL_PIN_LOW));
    assert(halGpioRead(pd2) == HAL_PIN_LOW);

    printf("Module 09 HAL GPIO tests passed.\n");
    return 0;
}
