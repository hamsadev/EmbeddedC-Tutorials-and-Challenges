#ifndef HAL_GPIO_H
#define HAL_GPIO_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    HAL_PORT_B = 0,
    HAL_PORT_C,
    HAL_PORT_D,
    HAL_PORT_COUNT
} HalPort;

typedef enum {
    HAL_DIR_INPUT = 0,
    HAL_DIR_INPUT_PULLUP,
    HAL_DIR_OUTPUT
} HalPinDir;

typedef enum {
    HAL_PIN_LOW = 0,
    HAL_PIN_HIGH = 1
} HalPinState;

/* Memory-mapped GPIO register block (matches ATmega328P PIN/DDR/PORT layout) */
typedef struct {
    volatile uint8_t pin;
    volatile uint8_t ddr;
    volatile uint8_t port;
} GpioPort;

_Static_assert(sizeof(GpioPort) == 3U, "GpioPort register block must be 3 contiguous bytes");

typedef struct {
    HalPort port;
    uint8_t pinNumber; /* 0..7 */
} HalGpioPin;

bool halGpioInit(HalGpioPin pinCfg, HalPinDir dir);
bool halGpioWrite(HalGpioPin pinCfg, HalPinState state);
bool halGpioToggle(HalGpioPin pinCfg);
HalPinState halGpioRead(HalGpioPin pinCfg);

#endif /* HAL_GPIO_H */
