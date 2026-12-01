#include "../../07-hal-and-drivers/examples/hal_gpio_win.h"
#include "../../07-hal-and-drivers/examples/led.h"
#include "../examples/event_bus.h"
#include "../examples/key_callback.h"
#include "../examples/logger.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint32_t cbCallCount = 0U;
static int16_t lastAlertTemp = 0;
static char lastLogLine[160];

static void testKeyCb(KeyEvent event, void *context) {
    (void)context;
    if (event == KEY_EVENT_PRESS) {
        cbCallCount++;
    }
}

static void onTestSensorAlert(const SystemEvent *ev, void *ctx) {
    (void)ctx;
    lastAlertTemp = ev->data.sensor.tempCelsius;
}

static void captureLogSink(const char *line) {
    snprintf(lastLogLine, sizeof(lastLogLine), "%s", line);
}

int main(void) {
    halGpioWinResetAll();

    /* 1. CallbackKey NULL & enable/disable safety */
    CallbackKey btn;
    HalGpioPin btnPin = {HAL_PORT_D, 2U};
    assert(callbackKeyInit(&btn, btnPin, true, 20U, 200U));

    /* NULL callback must not crash */
    halGpioWinSetExternalInput(btnPin, HAL_PIN_LOW);
    callbackKeyProcess(&btn, 10U);
    callbackKeyProcess(&btn, 10U);
    callbackKeyProcess(&btn, 10U);
    assert(cbCallCount == 0U);

    /* Release and register real callback */
    halGpioWinSetExternalInput(btnPin, HAL_PIN_HIGH);
    callbackKeyProcess(&btn, 10U);
    callbackKeyProcess(&btn, 10U);
    callbackKeyProcess(&btn, 10U);

    assert(callbackKeyRegister(&btn, testKeyCb, NULL));
    halGpioWinSetExternalInput(btnPin, HAL_PIN_LOW);
    callbackKeyProcess(&btn, 10U);
    callbackKeyProcess(&btn, 10U);
    callbackKeyProcess(&btn, 10U);
    assert(cbCallCount == 1U);

    /* Disabled callback (night mode) must not fire */
    callbackKeySetEnabled(&btn, false);
    halGpioWinSetExternalInput(btnPin, HAL_PIN_HIGH);
    callbackKeyProcess(&btn, 10U);
    callbackKeyProcess(&btn, 10U);
    callbackKeyProcess(&btn, 10U);
    halGpioWinSetExternalInput(btnPin, HAL_PIN_LOW);
    callbackKeyProcess(&btn, 10U);
    callbackKeyProcess(&btn, 10U);
    callbackKeyProcess(&btn, 10U);
    assert(cbCallCount == 1U);

    /* 2. Tagged Union + Function Pointer Dispatcher tests */
    EventDispatcher disp;
    eventDispatcherInit(&disp);
    assert(eventDispatcherRegister(&disp, EVENT_COUNT, onTestSensorAlert, NULL) == false);
    assert(eventDispatcherRegister(&disp, EVENT_SENSOR_ALERT, onTestSensorAlert, NULL));

    SystemEvent badEv = {.type = EVENT_COUNT};
    SystemEvent unregisteredEv = {.type = EVENT_TIMER_TICK};
    SystemEvent validEv = {.type = EVENT_SENSOR_ALERT, .data.sensor = {.sensorId = 3U, .tempCelsius = 92}};

    assert(eventDispatcherDispatch(&disp, &badEv) == false);
    assert(eventDispatcherDispatch(&disp, &unregisteredEv) == false);
    assert(eventDispatcherDispatch(&disp, &validEv) == true);
    assert(lastAlertTemp == 92);

    /* 3. Logger custom sink + __FILE__/__LINE__ formatting */
    loggerSetOutput(captureLogSink);
    LOG_INFO("Node=%u OK", 7U);
    assert(strstr(lastLogLine, "[INF]") != NULL);
    assert(strstr(lastLogLine, "test_m08_events_and_logger.c:") != NULL);
    assert(strstr(lastLogLine, "Node=7 OK") != NULL);
    loggerSetOutput(NULL);

    printf("Module 08 function pointer, event & logger tests passed.\n");
    return 0;
}
