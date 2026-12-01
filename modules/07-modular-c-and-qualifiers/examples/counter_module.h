#ifndef COUNTER_MODULE_H
#define COUNTER_MODULE_H

#include <stdint.h>

/* Intentional shared declaration using extern (defined once in counter_module.c) */
extern const uint8_t MODULE_VERSION_MAJOR;

void counterIncrement(void);
uint32_t counterGetValue(void);
uint32_t nextSequenceId(void);

#endif /* COUNTER_MODULE_H */
