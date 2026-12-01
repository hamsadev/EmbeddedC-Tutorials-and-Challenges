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
    set_sleep_mode(SLEEP_MODE_PWR_DOWN);
    sleep_enable();
    sleep_cpu();
#else
    for (;;) {
        ledToggle(&statusLed);
        printf("AVR LED state: %s\n", ledIsOn(&statusLed) ? "ON" : "OFF");
        _delay_ms(500);
    }
#endif
    return 0;
}
