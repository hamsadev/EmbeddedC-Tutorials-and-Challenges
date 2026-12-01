#include "../examples/hal_gpio.h"

#include <avr/interrupt.h>
#include <avr/io.h>
#include <avr/sleep.h>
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

    /* 1. Direct volatile uint8_t * register control */
    volatile uint8_t *ddrB = &DDRB;
    volatile uint8_t *portB = &PORTB;
    *ddrB |= (uint8_t)(1U << 4U);
    *portB |= (uint8_t)(1U << 4U);

    /* 2. Portable HAL using GpioPort * block */
    HalGpioPin ledPin = {.port = HAL_PORT_B, .pinNumber = 5U};
    halGpioInit(ledPin, HAL_DIR_OUTPUT);
    halGpioWrite(ledPin, HAL_PIN_HIGH);

    printf("AVR GPIO: PORTB=0x%02X\n", (unsigned int)PORTB);

    uartFlush();
    cli();
    SMCR = (uint8_t)((uint8_t)(SLEEP_MODE_PWR_DOWN) | (uint8_t)(1U << SE));
    sleep_cpu();
    return 0;
}
