#include <xc.h>
#include "timer.h"

void __interrupt() isr(void)
{
    static unsigned int ms = 0;

    if (TMR0IF)
    {
        TMR0 = 100;              /* reload for the next 1 ms */
        TMR0IF = 0;
        ticks++;

        if (++ms >= 1000)        /* 1000 ms = 1 second */
        {
            ms = 0;
            seconds++;
        }
    }
}