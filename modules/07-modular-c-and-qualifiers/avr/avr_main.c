#include "../examples/bit_macros.h"
#include "../examples/counter_module.h"

#include <avr/interrupt.h>
#include <avr/io.h>
#include <avr/pgmspace.h>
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

static const char flashBanner[] PROGMEM = "FLASH";

static FILE uartStdout = FDEV_SETUP_STREAM(uartPutChar, NULL, _FDEV_SETUP_WRITE);

int main(void) {
    uartInit9600();
    stdout = &uartStdout;

    volatile uint8_t *ddrB = &DDRB;
    volatile uint8_t *portB = &PORTB;
    uint32_t ops = 0U;

    REG_SET_AND_COUNT(*ddrB, 5U, ops);
    REG_SET_AND_COUNT(*portB, 5U, ops);
    counterIncrement();

    char firstFlashChar = (char)pgm_read_byte(&flashBanner[0]);
    printf("AVR Qualifiers v%" PRIu8 ": PORTB=0x%02X ops=%" PRIu32 " cnt=%" PRIu32 " flash=%c\n",
           MODULE_VERSION_MAJOR, (unsigned int)PORTB, ops, counterGetValue(), firstFlashChar);

    uartFlush();
    cli();
    SMCR = (uint8_t)((uint8_t)(SLEEP_MODE_PWR_DOWN) | (uint8_t)(1U << SE));
    sleep_cpu();
    return 0;
}
