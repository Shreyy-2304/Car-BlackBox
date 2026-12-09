#include <xc.h>
#include "timer.h"

volatile unsigned int ticks = 0;
volatile unsigned int seconds = 0;

void init_timer0(void)
{
    OPTION_REG = (OPTION_REG & 0xC0) | 0x04;   /* internal clock, prescaler 1:32 */
    TMR0 = 100;                                /* 156 counts x 32 = about 1 ms */
    TMR0IF = 0;
    TMR0IE = 1;
}

unsigned int get_ticks(void)
{
    unsigned int t;

    GIE = 0;                     /* stop the ISR while we read 2 bytes */
    t = ticks;
    GIE = 1;
    return t;
}

unsigned int get_seconds(void)
{
    unsigned int s;

    GIE = 0;
    s = seconds;
    GIE = 1;
    return s;
}