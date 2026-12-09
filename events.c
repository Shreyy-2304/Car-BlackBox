#include "events.h"
#include "dkp.h"

#define KEY_GEAR_UP     SW3
#define KEY_GEAR_DOWN   SW4
#define KEY_COLLISION   SW5

#define MAX_GEAR        6

static const char gear_name[7][3] = {"GR", "GN", "G1", "G2", "G3", "G4", "G5"};
static unsigned char gear = 1;                 /* 1 = GN, neutral */
static const char *latest = "ON";

void init_events(void)
{
    gear = 1;
    latest = "ON";                             /* first event after power on */
}

unsigned char check_event(unsigned char key)
{
    key = read_dkp(EDGE);        /* gives a key once per press */

    if (key == KEY_GEAR_UP && gear < MAX_GEAR)
    {
        gear++;
        latest = gear_name[gear];
        return 1;
    }
    else if (key == KEY_GEAR_DOWN && gear > 0)
    {
        gear--;
        latest = gear_name[gear];
        return 1;
    }
    else if (key == KEY_COLLISION)
    {
        latest = "C ";                         /* space keeps it 2 characters */
        return 1;
    }
    return 0;
}

const char *latest_event(void)
{
    return latest;
}