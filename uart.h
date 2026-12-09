#ifndef UART_H
#define UART_H

void init_uart(void);
void uart_putchar(char c);
void uart_print(const char *s);

#endif