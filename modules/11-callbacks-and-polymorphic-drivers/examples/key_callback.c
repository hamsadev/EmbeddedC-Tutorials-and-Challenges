#include "key_callback.h"

#include <stddef.h>

bool callbackKeyInit(CallbackKey *cbKey,
                     HalGpioPin gpio,
                     bool activeLow,
                     uint16_t debounceMs,
                     uint16_t longPressMs) {
    if (cbKey == NULL) {
        return false;
    }
    cbKey->callback = NULL;
    cbKey->context = NULL;
    cbKey->callbackEnabled = true;
    return keyInit(&cbKey->baseKey, gpio, activeLow, debounceMs, longPressMs);
}

bool callbackKeyRegister(CallbackKey *cbKey, KeyCallback callback, void *context) {
    if (cbKey == NULL) {
        return false;
    }
    cbKey->callback = callback;
    cbKey->context = context;
    return true;
}

void callbackKeySetEnabled(CallbackKey *cbKey, bool enabled) {
    if (cbKey != NULL) {
        cbKey->callbackEnabled = enabled;
    }
}

void callbackKeyProcess(CallbackKey *cbKey, uint16_t elapsedMs) {
    if (cbKey == NULL) {
        return;
    }
    KeyEvent ev = keyProcess(&cbKey->baseKey, elapsedMs);
    if (ev != KEY_EVENT_NONE && cbKey->callbackEnabled && cbKey->callback != NULL) {
        cbKey->callback(ev, cbKey->context);
    }
}
