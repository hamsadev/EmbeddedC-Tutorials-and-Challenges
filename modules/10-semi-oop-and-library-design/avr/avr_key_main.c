#include "../examples/key.h"
#include "../examples/led.h"

#include <avr/interrupt.h>
#include <avr/io.h>
#include <avr/sleep.h>
#include <stdio.h>

#ifndef SIMAVR_HEADLESS
static volatile uint32_t timerTickMs = 0U;

static void timer0Init1Ms(void) {
    TCCR0A = (uint8_t)(1U << WGM01);
    TCCR0B = (uint8_t)((1U << CS01) | (1U << CS00));
    OCR0A = 249U;
    TCNT0 = 0U;
    TIMSK0 = (uint8_t)(1U << OCIE0A);
}

ISR(TIMER0_COMPA_vect) {
    timerTickMs++;
}

static uint32_t getTickMsAtomic(void) {
    uint8_t savedSreg = SREG;
    cli();
    uint32_t snap = timerTickMs;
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
    Key button;
    HalGpioPin ledPin = {.port = HAL_PORT_B, .pinNumber = 5U};
    HalGpioPin btnPin = {.port = HAL_PORT_D, .pinNumber = 2U};

    ledInit(&statusLed, ledPin, false);
    keyInit(&button, btnPin, true, 30U, 500U);
    printf("AVR Key+LED ready (1 ms Timer0 Tick).\n");

#ifdef SIMAVR_HEADLESS
    for (uint8_t tick = 0U; tick < 5U; tick++) {
        (void)keyProcess(&button, 10U);
    }
    while ((UCSR0A & (uint8_t)(1U << TXC0)) == 0U) {
    }
    cli();
    SMCR = (uint8_t)((uint8_t)(SLEEP_MODE_PWR_DOWN) | (uint8_t)(1U << SE));
    sleep_cpu();
#else
    timer0Init1Ms();
    sei();
    uint32_t lastProcessMs = getTickMsAtomic();

    for (;;) {
        uint32_t nowMs = getTickMsAtomic();
        uint32_t elapsed = (uint32_t)(nowMs - lastProcessMs);
        if (elapsed >= 10U) {
            lastProcessMs = nowMs;
            KeyEvent ev = keyProcess(&button, (uint16_t)elapsed);
            if (ev == KEY_EVENT_PRESS) {
                ledToggle(&statusLed);
                printf("PRESS -> LED %s\n", ledIsOn(&statusLed) ? "ON" : "OFF");
            } else if (ev == KEY_EVENT_LONG_PRESS) {
                printf("LONG_PRESS\n");
            }
        }
    }
#endif
    return 0;
}
