#include "hal_gpio_win.h"

#include <stdio.h>

int main(void) {
    halGpioWinResetAll();

    HalGpioPin ledPin = {.port = HAL_PORT_B, .pinNumber = 5U};
    HalGpioPin btnPin = {.port = HAL_PORT_D, .pinNumber = 2U};

    halGpioInit(ledPin, HAL_DIR_OUTPUT);
    halGpioInit(btnPin, HAL_DIR_INPUT_PULLUP);

    halGpioWrite(ledPin, HAL_PIN_HIGH);
    printf("HAL PB5 after write HIGH -> %u\n", (unsigned int)halGpioWinInspectOutput(ledPin));

    halGpioToggle(ledPin);
    printf("HAL PB5 after toggle     -> %u\n", (unsigned int)halGpioWinInspectOutput(ledPin));

    halGpioWinSetExternalInput(btnPin, HAL_PIN_LOW);
    printf("HAL PD2 input read       -> %s\n",
           (halGpioRead(btnPin) == HAL_PIN_LOW) ? "LOW (pressed)" : "HIGH");

    return 0;
}
