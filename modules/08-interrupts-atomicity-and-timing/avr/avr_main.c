#include "../examples/critical_section.h"
#include "../examples/spsc_ring.h"
#include "../examples/sys_tick.h"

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

static void uartFlush(void) {
    while ((UCSR0A & (uint8_t)(1U << TXC0)) == 0U) {
    }
}

static void timer0Init1Ms(void) {
    /* 16 MHz / 64 = 250 kHz; OCR0A = 249 -> 1000 Hz (1 ms CTC interrupt) */
    TCCR0A = (uint8_t)(1U << WGM01);
    TCCR0B = (uint8_t)((1U << CS01) | (1U << CS00));
    OCR0A = 249U;
    TCNT0 = 0U;
    TIMSK0 = (uint8_t)(1U << OCIE0A);
}

ISR(TIMER0_COMPA_vect) {
    sysTickIsrAdvance(1U);
}

static FILE uartStdout = FDEV_SETUP_STREAM(uartPutChar, NULL, _FDEV_SETUP_WRITE);

int main(void) {
    uartInit9600();
    stdout = &uartStdout;

    sysTickReset(0U);
    timer0Init1Ms();
    sei();

    uint32_t startMs = sysTickGetMs();
    uint32_t elapsed = 0U;
    while ((elapsed = sysTickElapsedSince(startMs)) < 5U) {
        /* Non-blocking polling loop driven by 1 ms hardware Timer0 ISR */
    }

    SpscRing ring;
    spscRingInit(&ring);
    CritState st = criticalSectionEnter();
    spscRingPushFromIsr(&ring, 0xA1U);
    spscRingPushFromIsr(&ring, 0xB2U);
    criticalSectionExit(st);

    uint8_t b0 = 0U;
    uint8_t b1 = 0U;
    (void)spscRingPopFromMain(&ring, &b0);
    (void)spscRingPopFromMain(&ring, &b1);

    printf("AVR Timer0 Tick: elapsed=%" PRIu32 " ms, rx=%02X %02X\n",
           elapsed, (unsigned int)b0, (unsigned int)b1);

    uartFlush();
    cli();
    SMCR = (uint8_t)((uint8_t)(SLEEP_MODE_PWR_DOWN) | (uint8_t)(1U << SE));
    sleep_cpu();
    return 0;
}
