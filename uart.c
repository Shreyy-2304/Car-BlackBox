#include <xc.h>
#include "uart.h"

void init_uart(void)
{
    TRISC6 = 1;             /* TX pin: the datasheet says set it to 1 */
    TRISC7 = 1;             /* RX pin: set it to 1 */

    SPBRG = 129;            /* 9600 baud: 20 MHz / (16 x 9600) - 1 */
    TXSTA = 0x24;           /* transmit ON, high speed mode */
    RCSTA = 0x90;           /* serial port ON, receiver ON */
}

void uart_putchar(char c)
{
    while (!TXIF);          /* wait until the last byte has gone out */
    TXREG = c;
}

void uart_print(const char *s)
{
    while (*s)
    {
        uart_putchar(*s++);
    }
}