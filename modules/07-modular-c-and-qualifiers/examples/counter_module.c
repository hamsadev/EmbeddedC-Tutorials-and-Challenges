#include "counter_module.h"

const uint8_t MODULE_VERSION_MAJOR = 1U;

/* Internal linkage (`static`): hidden from other .c files, prevents linker collisions */
static uint32_t internalCounter = 0U;

static uint32_t clampStep(uint32_t val) {
    return val + 1U;
}

void counterIncrement(void) {
    internalCounter = clampStep(internalCounter);
}

uint32_t counterGetValue(void) {
    return internalCounter;
}

uint32_t nextSequenceId(void) {
    /* Static local variable: persists across calls in .bss, not on Stack */
    static uint32_t seqId = 100U;
    seqId++;
    return seqId;
}
