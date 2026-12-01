#ifndef HAL_GPIO_WIN_H
#define HAL_GPIO_WIN_H

#include "hal_gpio.h"

/* Host-only simulation helpers for unit tests and Windows demos */
void halGpioWinResetAll(void);
bool halGpioWinSetExternalInput(HalGpioPin pinCfg, HalPinState state);
HalPinState halGpioWinInspectOutput(HalGpioPin pinCfg);

#endif /* HAL_GPIO_WIN_H */
