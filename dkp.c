#include "dkp.h"

void init_dkp(void)
{
    TRISB = TRISB | 0x3F;
}

char read_dkp(char trigger)
{
    if(trigger == LEVEL)
    {
        return PORTB & 0x3F;
    }
    else if(trigger == EDGE)
    {
        static int is_pressed = 0;
        if( ((PORTB & 0x3F) != 0x3F) && is_pressed == 0)
        {
            is_pressed = 1;
            return PORTB & 0x3F;
        }
        else if((PORTB & 0x3F) == 0x3F)
        {
            is_pressed = 0;
        }
        return 0x3F;
    }
    return 0x3F;
}
