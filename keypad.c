#include "keypad.h"
#include "dkp.h"
#include "timer.h"

#define LONG_PRESS_MS   2000
#define DEBOUNCE_MS     30

void init_keypad(void)
{
    init_dkp();
}

unsigned char get_key(void)
{
    static unsigned char holding = 0;       /* 1 = a key is being held */
    static unsigned char held_key = 0;
    static unsigned char long_sent = 0;
    static unsigned int  start = 0;

    unsigned char key = read_dkp(LEVEL);
    unsigned char result = KEY_NONE;
    unsigned int held;

    if (holding == 0)
    {
        if (key == SW1 || key == SW2)       /* UP or DOWN pressed */
        {
            held_key = key;
            start = get_ticks();
            long_sent = 0;
            holding = 1;
        }
    }
    else
    {
        held = get_ticks() - start;

        if (key == held_key)                /* still held */
        {
            if (long_sent == 0 && held >= LONG_PRESS_MS)
            {
                long_sent = 1;
                result = (held_key == SW1) ? KEY_UP_LONG : KEY_DOWN_LONG;
            }
        }
        else                                /* released */
        {
            if (long_sent == 0 && held >= DEBOUNCE_MS)
            {
                result = (held_key == SW1) ? KEY_UP_SHORT : KEY_DOWN_SHORT;
            }
            holding = 0;
        }
    }
    return result;
}
