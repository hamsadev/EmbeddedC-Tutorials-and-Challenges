#include "../examples/bit_macros.h"
#include "../examples/counter_module.h"

#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

static uint32_t internalCounter = 999U; /* Must NOT collide with counter_module.c's static internalCounter */

int main(void) {
    volatile uint8_t fakeReg = 0U;
    uint32_t ops = 0U;
    bool cond = false;

    if (cond)
        REG_SET_AND_COUNT(fakeReg, 3U, ops);
    else
        REG_SET_AND_COUNT(fakeReg, 2U, ops);

    assert(fakeReg == 0x04U);
    assert(ops == 1U);

    REG_CLEAR_BIT(fakeReg, 2U);
    assert(fakeReg == 0x00U);

    /* static inline must evaluate arguments once */
    int32_t x = 5;
    int32_t y = 8;
    assert(maxInt32(++x, ++y) == 9);
    assert(x == 6 && y == 9);

    counterIncrement();
    assert(counterGetValue() == 1U);
    assert(internalCounter == 999U);

    assert(nextSequenceId() == 101U);
    assert(nextSequenceId() == 102U);
    assert(MODULE_VERSION_MAJOR == 1U);

    printf("Module 07 modular C & qualifiers tests passed.\n");
    return 0;
}
