#include "../examples/telemetry_codec.h"

#include <avr/interrupt.h>
#include <avr/io.h>
#include <avr/sleep.h>
#include <inttypes.h>
#include <stdio.h>

static int uartPutChar(char ch, FILE *stream) {
    (void)stream;
    if (ch == '\n') {
        uartPutChar('\r', stream);
    }
    while ((UCSR0A & (uint8_t)(1U << UDRE0)) == 0U) {
        /* Wait for UART transmit buffer to be empty */
    }
    UDR0 = (uint8_t)ch;
    return 0;
}

static void uartInit9600(void) {
    UBRR0H = 0U;
    UBRR0L = 103U; /* 9600 bps @ 16 MHz */
    UCSR0B = (uint8_t)(1U << TXEN0);
    UCSR0C = (uint8_t)((1U << UCSZ01) | (1U << UCSZ00));
}

static void uartFlush(void) {
    while ((UCSR0A & (uint8_t)(1U << TXC0)) == 0U) {
        /* Wait until shift register finishes transmitting */
    }
}

static FILE uartStdout = FDEV_SETUP_STREAM(uartPutChar, NULL, _FDEV_SETUP_WRITE);

int main(void) {
    uartInit9600();
    stdout = &uartStdout;

    TelemetryFrame txFrame = {
        .nodeId = 0x2AU,
        .voltageMv = 4985U,
        .tempDeciC = -125,
        .uptimeSec = 0x01020304UL
    };

    uint8_t wireBytes[TELEMETRY_WIRE_SIZE] = {0};
    serializeTelemetryBe(&txFrame, wireBytes, sizeof(wireBytes));

    printf("AVR sizeof(TelemetryFrame)=%u, WireSize=%u\n",
           (unsigned int)sizeof(TelemetryFrame), TELEMETRY_WIRE_SIZE);
    printf("AVR Wire:");
    for (size_t i = 0U; i < TELEMETRY_WIRE_SIZE; i++) {
        printf(" %02X", (unsigned int)wireBytes[i]);
    }
    printf("\n");

    TelemetryFrame rxFrame = {0};
    if (deserializeTelemetryBe(wireBytes, sizeof(wireBytes), &rxFrame)) {
        printf("AVR Decoded: node=0x%02X v=%" PRIu16 " t=%" PRId16 "\n",
               (unsigned int)rxFrame.nodeId, rxFrame.voltageMv, rxFrame.tempDeciC);
    }

    uartFlush();
    cli();
    SMCR = (uint8_t)((uint8_t)(SLEEP_MODE_PWR_DOWN) | (uint8_t)(1U << SE));
    sleep_cpu();

    return 0;
}
