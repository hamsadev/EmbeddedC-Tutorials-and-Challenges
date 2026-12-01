#include "../examples/event_bus.h"
#include "../examples/logger.h"

#include <avr/interrupt.h>
#include <avr/io.h>
#include <avr/sleep.h>
#include <inttypes.h>
#include <stdio.h>

static void uartInit9600(void) {
    UBRR0H = 0U;
    UBRR0L = 103U;
    UCSR0B = (uint8_t)(1U << TXEN0);
    UCSR0C = (uint8_t)((1U << UCSZ01) | (1U << UCSZ00));
}

static void uartPutCharRaw(char ch) {
    while ((UCSR0A & (uint8_t)(1U << UDRE0)) == 0U) {
    }
    UDR0 = (uint8_t)ch;
}

static void avrUartLogSink(const char *formattedLine) {
    if (formattedLine == NULL) {
        return;
    }
    for (const char *p = formattedLine; *p != '\0'; p++) {
        uartPutCharRaw(*p);
    }
    uartPutCharRaw('\r');
    uartPutCharRaw('\n');
}

static void uartFlush(void) {
    while ((UCSR0A & (uint8_t)(1U << TXC0)) == 0U) {
    }
}

static void onAvrSensorAlert(const SystemEvent *ev, void *ctx) {
    (void)ctx;
    LOG_ERROR("AVR Alert: sensor=%" PRIu8 " temp=%" PRId16 " C", ev->data.sensor.sensorId, ev->data.sensor.tempCelsius);
}

int main(void) {
    uartInit9600();
    loggerSetOutput(avrUartLogSink);

    LOG_INFO("AVR UART Logger ready");

    EventDispatcher dispatcher;
    eventDispatcherInit(&dispatcher);
    eventDispatcherRegister(&dispatcher, EVENT_SENSOR_ALERT, onAvrSensorAlert, NULL);

    SystemEvent alert = {.type = EVENT_SENSOR_ALERT, .data.sensor = {.sensorId = 1U, .tempCelsius = 82}};
    eventDispatcherDispatch(&dispatcher, &alert);

    uartFlush();
    cli();
    SMCR = (uint8_t)((uint8_t)(SLEEP_MODE_PWR_DOWN) | (uint8_t)(1U << SE));
    sleep_cpu();
    return 0;
}
