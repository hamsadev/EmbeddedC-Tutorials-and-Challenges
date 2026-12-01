#include "hal_gpio_win.h"

#include <stddef.h>

static GpioPort simPorts[HAL_PORT_COUNT];

static volatile GpioPort *getPortBlock(HalPort port) {
    if ((uint8_t)port >= (uint8_t)HAL_PORT_COUNT) {
        return NULL;
    }
    return &simPorts[port];
}

static bool isPinValid(HalGpioPin pinCfg) {
    return ((uint8_t)pinCfg.port < (uint8_t)HAL_PORT_COUNT) && (pinCfg.pinNumber < 8U);
}

bool halGpioInit(HalGpioPin pinCfg, HalPinDir dir) {
    if (!isPinValid(pinCfg)) {
        return false;
    }
    volatile GpioPort *regs = getPortBlock(pinCfg.port);
    uint8_t mask = (uint8_t)(1U << pinCfg.pinNumber);

    if (dir == HAL_DIR_OUTPUT) {
        regs->ddr |= mask;
    } else if (dir == HAL_DIR_INPUT_PULLUP) {
        regs->ddr &= (uint8_t)(~mask);
        regs->port |= mask;
        regs->pin |= mask; /* Default pulled-up idle state in simulator */
    } else {
        regs->ddr &= (uint8_t)(~mask);
        regs->port &= (uint8_t)(~mask);
    }
    return true;
}

bool halGpioWrite(HalGpioPin pinCfg, HalPinState state) {
    if (!isPinValid(pinCfg)) {
        return false;
    }
    volatile GpioPort *regs = getPortBlock(pinCfg.port);
    uint8_t mask = (uint8_t)(1U << pinCfg.pinNumber);

    if (state == HAL_PIN_HIGH) {
        regs->port |= mask;
    } else {
        regs->port &= (uint8_t)(~mask);
    }
    return true;
}

bool halGpioToggle(HalGpioPin pinCfg) {
    if (!isPinValid(pinCfg)) {
        return false;
    }
    volatile GpioPort *regs = getPortBlock(pinCfg.port);
    uint8_t mask = (uint8_t)(1U << pinCfg.pinNumber);
    regs->port ^= mask;
    return true;
}

HalPinState halGpioRead(HalGpioPin pinCfg) {
    if (!isPinValid(pinCfg)) {
        return HAL_PIN_LOW;
    }
    volatile GpioPort *regs = getPortBlock(pinCfg.port);
    uint8_t mask = (uint8_t)(1U << pinCfg.pinNumber);
    if ((regs->ddr & mask) != 0U) {
        return ((regs->port & mask) != 0U) ? HAL_PIN_HIGH : HAL_PIN_LOW;
    }
    return ((regs->pin & mask) != 0U) ? HAL_PIN_HIGH : HAL_PIN_LOW;
}

void halGpioWinResetAll(void) {
    for (uint8_t i = 0U; i < (uint8_t)HAL_PORT_COUNT; i++) {
        simPorts[i].pin = 0U;
        simPorts[i].ddr = 0U;
        simPorts[i].port = 0U;
    }
}

bool halGpioWinSetExternalInput(HalGpioPin pinCfg, HalPinState state) {
    if (!isPinValid(pinCfg)) {
        return false;
    }
    volatile GpioPort *regs = getPortBlock(pinCfg.port);
    uint8_t mask = (uint8_t)(1U << pinCfg.pinNumber);
    if (state == HAL_PIN_HIGH) {
        regs->pin |= mask;
    } else {
        regs->pin &= (uint8_t)(~mask);
    }
    return true;
}

HalPinState halGpioWinInspectOutput(HalGpioPin pinCfg) {
    if (!isPinValid(pinCfg)) {
        return HAL_PIN_LOW;
    }
    volatile GpioPort *regs = getPortBlock(pinCfg.port);
    uint8_t mask = (uint8_t)(1U << pinCfg.pinNumber);
    return ((regs->port & mask) != 0U) ? HAL_PIN_HIGH : HAL_PIN_LOW;
}
