#include "../examples/bit_macros.h"
#include "../examples/counter_module.h"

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

    printf("AVR Qualifiers v%" PRIu8 ": PORTB=0x%02X ops=%" PRIu32 " cnt=%" PRIu32 "\n",
           MODULE_VERSION_MAJOR, (unsigned int)PORTB, ops, counterGetValue());

    uartFlush();
    cli();
    set_sleep_mode(SLEEP_MODE_PWR_DOWN);
    sleep_enable();
    sleep_cpu();
    return 0;
}
