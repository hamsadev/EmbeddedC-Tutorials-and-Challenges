#include "embedded_assert.h"
#include "event_bus.h"
#include "hal_gpio_win.h"
#include "led.h"
#include "logger.h"

#include <inttypes.h>
#include <stdio.h>

static Led *safeStateLed = NULL;

static void handleKeyEvent(const SystemEvent *ev, void *ctx) {
    Led *led = (Led *)ctx;
    if (ev->data.key.pressed && led != NULL) {
        ledToggle(led);
    }
    const char *pressedStr = ev->data.key.pressed ? "YES" : "NO";
    const char *ledStr = (led != NULL && ledIsOn(led)) ? "ON" : "OFF";
    LOG_INFO("Dispatcher: keyId=%" PRIu8 " pressed=%s -> LED=%s", ev->data.key.keyId, pressedStr, ledStr);
}

static void handleSensorAlert(const SystemEvent *ev, void *ctx) {
    (void)ctx;
    LOG_ERROR("Dispatcher: sensor=%" PRIu8 " over-temp=%" PRId16 " C", ev->data.sensor.sensorId, ev->data.sensor.tempCelsius);
}

static void cbAlpha(void) {
    printf("CallbackUnion slot 0 executed\n");
}

static void cbBeta(void) {
    printf("CallbackUnion slot 1 executed\n");
}

static void enterSafeStateHook(const char *file, uint32_t line, const char *expr) {
    (void)file;
    (void)line;
    (void)expr;
    if (safeStateLed != NULL) {
        ledOff(safeStateLed);
    }
    printf("SafeState active: LED forced OFF (ready for WDT/IWDG reset)\n");
}

int main(void) {
    halGpioWinResetAll();

    Led statusLed;
    HalGpioPin ledPin = {HAL_PORT_B, 5U};
    ledInit(&statusLed, ledPin, false);
    safeStateLed = &statusLed;

    /* 1. Tagged Union + Function Pointer Table Dispatcher */
    EventDispatcher dispatcher;
    eventDispatcherInit(&dispatcher);
    eventDispatcherRegister(&dispatcher, EVENT_KEY, handleKeyEvent, &statusLed);
    eventDispatcherRegister(&dispatcher, EVENT_SENSOR_ALERT, handleSensorAlert, NULL);

    SystemEvent keyEv = {.type = EVENT_KEY, .data.key = {.keyId = 1U, .pressed = true}};
    SystemEvent alertEv = {.type = EVENT_SENSOR_ALERT, .data.sensor = {.sensorId = 2U, .tempCelsius = 85}};
    eventDispatcherDispatch(&dispatcher, &keyEv);
    eventDispatcherDispatch(&dispatcher, &alertEv);

    /* 2. CallbackUnion pattern */
    CallbackUnion cbGroup = {.named = {.onStart = cbAlpha, .onTick = cbBeta, .onStop = NULL}};
    for (size_t i = 0U; i < 3U; i++) {
        if (cbGroup.list[i] != NULL) {
            cbGroup.list[i]();
        }
    }

    /* 3. Embedded Assert & Safe State transition (no exit() in firmware) */
    embeddedAssertSetHook(enterSafeStateHook);
    int16_t sensorRangeMv = 6200;
    EMBEDDED_ASSERT(sensorRangeMv <= 5000);

    return 0;
}
