#include "byte_stream.h"
#include "hal_gpio_win.h"
#include "key_callback.h"
#include "led.h"

#include <stdio.h>

static void onKeyAction(KeyEvent event, void *context) {
    Led *led = (Led *)context;
    if (event == KEY_EVENT_PRESS && led != NULL) {
        ledToggle(led);
        printf("Callback toggled LED -> %s\n", ledIsOn(led) ? "ON" : "OFF");
    }
}

/* Single polymorphic application function works with ANY StreamOps backend */
static void sendBanner(ByteStream *target, const char *tag) {
    streamInit(target);
    streamSendString(target, tag);
}

int main(void) {
    halGpioWinResetAll();

    /* 1. Callback Pattern: Key owns behavior hook without knowing led.h */
    Led statusLed;
    CallbackKey button;
    HalGpioPin ledPin = {HAL_PORT_B, 5U};
    HalGpioPin btnPin = {HAL_PORT_D, 2U};

    ledInit(&statusLed, ledPin, false);
    callbackKeyInit(&button, btnPin, true, 20U, 200U);
    callbackKeyRegister(&button, onKeyAction, &statusLed);

    halGpioWinSetExternalInput(btnPin, HAL_PIN_LOW);
    callbackKeyProcess(&button, 10U);
    callbackKeyProcess(&button, 10U);
    callbackKeyProcess(&button, 10U);

    /* 2. Semi-OOP Polymorphism: same sendBanner() on two concrete drivers */
    ByteStream s1;
    MemStreamCtx memCtx;
    memStreamBind(&s1, &memCtx);
    sendBanner(&s1, "hal-ok");

    printf("MemStream received %zu bytes: ", memCtx.writePos);
    uint8_t b = 0U;
    while (streamReadByte(&s1, &b)) {
        putchar((char)b);
    }
    putchar('\n');

    ByteStream s2;
    UpperStreamCtx upperCtx;
    upperStreamBind(&s2, &upperCtx);
    sendBanner(&s2, "hal-ok");
    printf("UpperStream output: %s\n", upperCtx.preview);

    return 0;
}
