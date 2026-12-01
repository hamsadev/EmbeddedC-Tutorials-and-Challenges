#ifndef KEY_CALLBACK_H
#define KEY_CALLBACK_H

#include "../../07-hal-and-drivers/examples/key.h"

typedef void (*KeyCallback)(KeyEvent event, void *context);

typedef struct {
    Key baseKey;
    KeyCallback callback;
    void *context;
    bool callbackEnabled;
} CallbackKey;

bool callbackKeyInit(CallbackKey *cbKey,
                     HalGpioPin gpio,
                     bool activeLow,
                     uint16_t debounceMs,
                     uint16_t longPressMs);
bool callbackKeyRegister(CallbackKey *cbKey, KeyCallback callback, void *context);
void callbackKeySetEnabled(CallbackKey *cbKey, bool enabled);
void callbackKeyProcess(CallbackKey *cbKey, uint16_t elapsedMs);

#endif /* KEY_CALLBACK_H */
