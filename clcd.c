#include <xc.h>
#include "clcd.h"

static void clcd_write(unsigned char byte, unsigned char mode)
{
    CLCD_RS = (mode != 0);          /* 0 = command, 1 = data */
    CLCD_DATA_PORT = byte;          /* all 8 bits at once */

    CLCD_EN = HI;                   /* pulse EN to send the byte */
    __delay_us(10);
    CLCD_EN = LOW;

    __delay_us(100);                /* wait for the LCD to finish */
}

void init_clcd(void)
{
    CLCD_DATA_PORT_DDR = 0x00;      /* PORTD as output */
    CLCD_RS_DDR = 0;
    CLCD_EN_DDR = 0;

    CLCD_EN = LOW;
    __delay_ms(30);                 /* wait after power on */

    clcd_write(TWO_LINES_5x8_8_BIT_MODE, INST_MODE);   /* 0x38 */
    __delay_ms(5);
    clcd_write(TWO_LINES_5x8_8_BIT_MODE, INST_MODE);
    __delay_ms(1);
    clcd_write(TWO_LINES_5x8_8_BIT_MODE, INST_MODE);

    clcd_write(DISP_ON_AND_CURSOR_OFF, INST_MODE);     /* 0x0C */
    clcd_write(CLEAR_DISP_SCREEN, INST_MODE);          /* 0x01 */
    __delay_ms(2);                  /* clear is slow */
}

void clcd_clear(void)
{
    clcd_write(CLEAR_DISP_SCREEN, INST_MODE);
    __delay_ms(2);                  /* clear is slow */
}

void clcd_putch(const char data, unsigned char addr)
{
    clcd_write(addr, INST_MODE);    /* set the position */
    clcd_write(data, DATA_MODE);    /* write one character */
}

void clcd_print(const char *str, unsigned char addr)
{
    clcd_write(addr, INST_MODE);    /* set the start position */
    while (*str)
    {
        clcd_write(*str++, DATA_MODE);
    }
}