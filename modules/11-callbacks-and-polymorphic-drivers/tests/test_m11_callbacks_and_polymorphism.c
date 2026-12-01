#include "../examples/byte_stream.h"
#include "../examples/hal_gpio_win.h"
#include "../examples/key_callback.h"
#include "../examples/led.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint32_t cbCount = 0U;

static void onTestKey(KeyEvent event, void *ctx) {
    (void)ctx;
    if (event == KEY_EVENT_PRESS) {
        cbCount++;
    }
}

int main(void) {
    halGpioWinResetAll();

    /* 1. CallbackKey NULL & night-mode enable/disable */
    CallbackKey btn;
    HalGpioPin btnPin = {HAL_PORT_D, 2U};
    assert(callbackKeyInit(&btn, btnPin, true, 20U, 200U));

    halGpioWinSetExternalInput(btnPin, HAL_PIN_LOW);
    callbackKeyProcess(&btn, 10U);
    callbackKeyProcess(&btn, 10U);
    callbackKeyProcess(&btn, 10U);
    assert(cbCount == 0U); /* NULL callback safe */

    halGpioWinSetExternalInput(btnPin, HAL_PIN_HIGH);
    callbackKeyProcess(&btn, 10U);
    callbackKeyProcess(&btn, 10U);
    callbackKeyProcess(&btn, 10U);

    assert(callbackKeyRegister(&btn, onTestKey, NULL));
    halGpioWinSetExternalInput(btnPin, HAL_PIN_LOW);
    callbackKeyProcess(&btn, 10U);
    callbackKeyProcess(&btn, 10U);
    callbackKeyProcess(&btn, 10U);
    assert(cbCount == 1U);

    /* 2. Polymorphic ByteStream tests (NULL guards + 2 backends) */
    assert(streamInit(NULL) == false);
    assert(streamWriteByte(NULL, 0x41U) == false);

    ByteStream sMem;
    MemStreamCtx mCtx;
    assert(memStreamBind(&sMem, &mCtx));
    assert(streamInit(&sMem));
    assert(streamSendString(&sMem, "ABC"));
    uint8_t out = 0U;
    assert(streamReadByte(&sMem, &out) && out == 'A');
    assert(streamReadByte(&sMem, &out) && out == 'B');
    assert(streamReadByte(&sMem, &out) && out == 'C');
    assert(streamReadByte(&sMem, &out) == false);

    ByteStream sUp;
    UpperStreamCtx uCtx;
    assert(upperStreamBind(&sUp, &uCtx));
    assert(streamInit(&sUp));
    assert(streamSendString(&sUp, "avr-328p"));
    assert(strcmp(uCtx.preview, "AVR-328P") == 0);
    /* Write-only stream has readByte == NULL -> must fail safely without crash */
    assert(streamReadByte(&sUp, &out) == false);

    printf("Module 11 callbacks & polymorphism tests passed.\n");
    return 0;
}
