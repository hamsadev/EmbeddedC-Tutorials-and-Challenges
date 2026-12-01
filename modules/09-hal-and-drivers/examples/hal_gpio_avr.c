#include "hal_gpio.h"

#include <avr/io.h>
#include <stddef.h>

/* ATmega328P memory-mapped register base pointers for PINx/DDRx/PORTx */
static volatile GpioPort *getAvrPortBlock(HalPort port) {
    switch (port) {
        case HAL_PORT_B:
            return (volatile GpioPort *)(&PINB);
        case HAL_PORT_C:
            return (volatile GpioPort *)(&PINC);
        case HAL_PORT_D:
            return (volatile GpioPort *)(&PIND);
        default:
            return NULL;
    }
}

static bool isPinValid(HalGpioPin pinCfg) {
    return ((uint8_t)pinCfg.port < (uint8_t)HAL_PORT_COUNT) && (pinCfg.pinNumber < 8U);
}

bool halGpioInit(HalGpioPin pinCfg, HalPinDir dir) {
    if (!isPinValid(pinCfg)) {
        return false;
    }
    volatile GpioPort *regs = getAvrPortBlock(pinCfg.port);
    if (regs == NULL) {
        return false;
    }
    uint8_t mask = (uint8_t)(1U << pinCfg.pinNumber);

    if (dir == HAL_DIR_OUTPUT) {
        regs->ddr |= mask;
    } else if (dir == HAL_DIR_INPUT_PULLUP) {
        regs->ddr &= (uint8_t)(~mask);
        regs->port |= mask;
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
    volatile GpioPort *regs = getAvrPortBlock(pinCfg.port);
    if (regs == NULL) {
        return false;
    }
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
    volatile GpioPort *regs = getAvrPortBlock(pinCfg.port);
    if (regs == NULL) {
        return false;
    }
    /* On ATmega328P, writing 1 to PINx toggles the corresponding PORTx bit */
    regs->pin = (uint8_t)(1U << pinCfg.pinNumber);
    return true;
}

HalPinState halGpioRead(HalGpioPin pinCfg) {
    if (!isPinValid(pinCfg)) {
        return HAL_PIN_LOW;
    }
    volatile GpioPort *regs = getAvrPortBlock(pinCfg.port);
    if (regs == NULL) {
        return HAL_PIN_LOW;
    }
    uint8_t mask = (uint8_t)(1U << pinCfg.pinNumber);
    return ((regs->pin & mask) != 0U) ? HAL_PIN_HIGH : HAL_PIN_LOW;
}
