#include "../../07-hal-and-drivers/examples/hal_gpio_win.h"
#include "../../07-hal-and-drivers/examples/led.h"
#include "event_bus.h"
#include "key_callback.h"
#include "logger.h"

#include <inttypes.h>
#include <stdio.h>

static void onKeyAction(KeyEvent event, void *context) {
    Led *led = (Led *)context;
    if (event == KEY_EVENT_PRESS && led != NULL) {
        ledToggle(led);
        LOG_INFO("Callback toggled LED -> %s", ledIsOn(led) ? "ON" : "OFF");
    }
}

static void handleKeyEvent(const SystemEvent *ev, void *ctx) {
    (void)ctx;
    LOG_INFO("Dispatcher: keyId=%" PRIu8 " pressed=%s",
             ev->data.key.keyId, ev->data.key.pressed ? "YES" : "NO");
}

static void handleSensorAlert(const SystemEvent *ev, void *ctx) {
    (void)ctx;
    LOG_ERROR("Dispatcher: sensor=%" PRIu8 " over-temp=%" PRId16 " C",
              ev->data.sensor.sensorId, ev->data.sensor.tempCelsius);
}

static void cbAlpha(void) {
    printf("CallbackUnion slot 0 executed\n");
}

static void cbBeta(void) {
    printf("CallbackUnion slot 1 executed\n");
}

int main(void) {
    halGpioWinResetAll();

    Led statusLed;
    CallbackKey button;
    HalGpioPin ledPin = {HAL_PORT_B, 5U};
    HalGpioPin btnPin = {HAL_PORT_D, 2U};

    ledInit(&statusLed, ledPin, false);
    callbackKeyInit(&button, btnPin, true, 20U, 200U);
    callbackKeyRegister(&button, onKeyAction, &statusLed);

    /* Decoupled Key -> Callback triggers LED without key.c knowing led.h */
    halGpioWinSetExternalInput(btnPin, HAL_PIN_LOW);
    callbackKeyProcess(&button, 10U);
    callbackKeyProcess(&button, 10U);
    callbackKeyProcess(&button, 10U);

    /* Tagged Union + Function Pointer Table Dispatcher */
    EventDispatcher dispatcher;
    eventDispatcherInit(&dispatcher);
    eventDispatcherRegister(&dispatcher, EVENT_KEY, handleKeyEvent, NULL);
    eventDispatcherRegister(&dispatcher, EVENT_SENSOR_ALERT, handleSensorAlert, NULL);

    SystemEvent keyEv = {.type = EVENT_KEY, .data.key = {.keyId = 1U, .pressed = true}};
    SystemEvent alertEv = {.type = EVENT_SENSOR_ALERT, .data.sensor = {.sensorId = 2U, .tempCelsius = 85}};
    eventDispatcherDispatch(&dispatcher, &keyEv);
    eventDispatcherDispatch(&dispatcher, &alertEv);

    /* CallbackUnion pattern */
    CallbackUnion cbGroup = {.named = {.onStart = cbAlpha, .onTick = cbBeta, .onStop = NULL}};
    for (size_t i = 0U; i < 3U; i++) {
        if (cbGroup.list[i] != NULL) {
            cbGroup.list[i]();
        }
    }

    return 0;
}
