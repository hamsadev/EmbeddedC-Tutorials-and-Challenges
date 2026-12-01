#include "../examples/key.h"
#include "../examples/led.h"

#include <avr/interrupt.h>
#include <avr/io.h>
#include <avr/sleep.h>
#include <stdio.h>
#include <util/delay.h>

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
    printf("AVR Key+LED ready.\n");

#ifdef SIMAVR_HEADLESS
    for (uint8_t tick = 0U; tick < 5U; tick++) {
        (void)keyProcess(&button, 10U);
    }
    while ((UCSR0A & (uint8_t)(1U << TXC0)) == 0U) {
    }
    cli();
    set_sleep_mode(SLEEP_MODE_PWR_DOWN);
    sleep_enable();
    sleep_cpu();
#else
    for (;;) {
        KeyEvent ev = keyProcess(&button, 10U);
        if (ev == KEY_EVENT_PRESS) {
            ledToggle(&statusLed);
            printf("PRESS -> LED %s\n", ledIsOn(&statusLed) ? "ON" : "OFF");
        } else if (ev == KEY_EVENT_LONG_PRESS) {
            printf("LONG_PRESS\n");
        }
        _delay_ms(10);
    }
#endif
    return 0;
}
