#ifndef EMBEDDED_ASSERT_H
#define EMBEDDED_ASSERT_H

#include <stdbool.h>
#include <stdint.h>

typedef void (*FaultHookFn)(const char *file, uint32_t line, const char *expr);

void embeddedAssertSetHook(FaultHookFn hook);
void embeddedAssertFail(const char *file, uint32_t line, const char *expr);

#define EMBEDDED_ASSERT(expr)                                                     \
    do {                                                                          \
        if (!(expr)) {                                                            \
            embeddedAssertFail(__FILE__, (uint32_t)__LINE__, #expr);              \
        }                                                                         \
    } while (0)

#endif /* EMBEDDED_ASSERT_H */
