#include "../examples/led.h"

#include <avr/interrupt.h>
#include <avr/io.h>
#include <avr/sleep.h>
#include <stdio.h>

#ifndef SIMAVR_HEADLESS
static volatile uint32_t ledTickMs = 0U;

static void timer0Init1Ms(void) {
    TCCR0A = (uint8_t)(1U << WGM01);
    TCCR0B = (uint8_t)((1U << CS01) | (1U << CS00));
    OCR0A = 249U;
    TCNT0 = 0U;
    TIMSK0 = (uint8_t)(1U << OCIE0A);
}

ISR(TIMER0_COMPA_vect) {
    ledTickMs++;
}

static uint32_t getLedTickMsAtomic(void) {
    uint8_t savedSreg = SREG;
    cli();
    uint32_t snap = ledTickMs;
    SREG = savedSreg;
    return snap;
}
#endif

static int uartPutChar(char ch, FILE *stream) {
    (void)stream;
    if (ch == '\n') {
        uartPutChar('\r', stream);
    }
    while ((UCSR0A & (uint8_t)(1U << UDRE0)) == 0U) {
    }
    UDR0 = (uint8_t)ch;
    return 0;
}

static void uartInit9600(void) {
    UBRR0H = 0U;
    UBRR0L = 103U;
    UCSR0B = (uint8_t)(1U << TXEN0);
    UCSR0C = (uint8_t)((1U << UCSZ01) | (1U << UCSZ00));
}

static FILE uartStdout = FDEV_SETUP_STREAM(uartPutChar, NULL, _FDEV_SETUP_WRITE);

int main(void) {
    uartInit9600();
    stdout = &uartStdout;

    Led statusLed;
    HalGpioPin ledPin = {.port = HAL_PORT_B, .pinNumber = 5U};
    ledInit(&statusLed, ledPin, false);

#ifdef SIMAVR_HEADLESS
    for (uint8_t i = 0U; i < 4U; i++) {
        ledToggle(&statusLed);
        printf("AVR LED state: %s\n", ledIsOn(&statusLed) ? "ON" : "OFF");
    }
    while ((UCSR0A & (uint8_t)(1U << TXC0)) == 0U) {
    }
    cli();
    SMCR = (uint8_t)((uint8_t)(SLEEP_MODE_PWR_DOWN) | (uint8_t)(1U << SE));
    sleep_cpu();
#else
    timer0Init1Ms();
    sei();
    uint32_t lastBlinkMs = getLedTickMsAtomic();

    for (;;) {
        uint32_t nowMs = getLedTickMsAtomic();
        if ((uint32_t)(nowMs - lastBlinkMs) >= 500U) {
            lastBlinkMs = nowMs;
            ledToggle(&statusLed);
            printf("AVR LED state: %s\n", ledIsOn(&statusLed) ? "ON" : "OFF");
        }
    }
#endif
    return 0;
}
