#include "../examples/embedded_assert.h"
#include "../examples/event_bus.h"
#include "../examples/logger.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static int16_t lastAlertTemp = 0;
static char lastLogLine[160];
static uint32_t assertFailCount = 0U;
static uint32_t assertLastLine = 0U;

static void onTestSensorAlert(const SystemEvent *ev, void *ctx) {
    (void)ctx;
    lastAlertTemp = ev->data.sensor.tempCelsius;
}

static void captureLogSink(const char *line) {
    snprintf(lastLogLine, sizeof(lastLogLine), "%s", line);
}

static void testFaultHook(const char *file, uint32_t line, const char *expr) {
    (void)file;
    (void)expr;
    assertFailCount++;
    assertLastLine = line;
}

int main(void) {
    /* 1. Tagged Union + Function Pointer Dispatcher tests */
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

    /* 2. Logger custom sink + __FILE__/__LINE__ formatting */
    loggerSetOutput(captureLogSink);
    LOG_INFO("Node=%u OK", 7U);
    assert(strstr(lastLogLine, "[INF]") != NULL);
    assert(strstr(lastLogLine, "test_m12_events_and_architecture.c:") != NULL);
    assert(strstr(lastLogLine, "Node=7 OK") != NULL);

    /* 3. Embedded Assert hook verification */
    embeddedAssertSetHook(testFaultHook);
    EMBEDDED_ASSERT(1U == 1U);
    assert(assertFailCount == 0U);
    EMBEDDED_ASSERT(2U == 3U);
    assert(assertFailCount == 1U);
    assert(assertLastLine > 0U);
    assert(strstr(lastLogLine, "ASSERT FAILED") != NULL);
    embeddedAssertSetHook(NULL);
    loggerSetOutput(NULL);

    printf("Module 12 events, logger & architecture tests passed.\n");
    return 0;
}
