#ifndef BIT_MACROS_H
#define BIT_MACROS_H

#include <stdint.h>

#define BIT_MASK(bit) ((uint8_t)(1U << (bit)))

/* Multi-statement macro wrapped safely in do { ... } while (0) */
#define REG_SET_AND_COUNT(reg, bit, opsCounter) \
    do {                                        \
        (reg) |= BIT_MASK(bit);                 \
        (opsCounter)++;                         \
    } while (0)

#define REG_CLEAR_BIT(reg, bit)                 \
    do {                                        \
        (reg) &= (uint8_t)(~BIT_MASK(bit));     \
    } while (0)

typedef struct {
    uint8_t portId;
    uint8_t pinNumber;
    uint8_t activeLow;
    uint8_t reserved;
} GpioDescriptor;

_Static_assert(sizeof(GpioDescriptor) == 4U, "GpioDescriptor must be exactly 4 bytes");

#endif /* BIT_MACROS_H */
