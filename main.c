/*
 * File:   main.c
 * Author: deshm
 *
 * Created on 1 December, 2026, 12:34 PM
 */


#include <xc.h>
#include "clcd.h"
#include "adc.h"
#include "timer.h"
#include "i2c.h"
#include "ds1307.h"
#include "events.h"
#include "log.h"
#include "keypad.h"
#include "dkp.h"
#include "ui.h"
#include "uart.h"

#pragma config WDTE = OFF

static unsigned char get_speed(void)
{
    unsigned char s = read_adc() / 10;      /* 0 to 1023 becomes 0 to 102 */
    if (s > 99)
        s = 99;
    return s;
}

void init_config(void)
{
    init_clcd();
    init_adc();
    init_timer0();
    init_i2c();
    init_ds1307();
    init_events();
    init_log();
    init_keypad();
    init_uart();
}

void main(void)
{
    unsigned char key, ekey, new_event;
    unsigned char speed;
    unsigned char hh, mm, ss;
    
    init_config();
    GIE = 1;
    
     /* first event after power on or reset */
    speed = get_speed();
    ds1307_read_time(&hh, &mm, &ss);
    log_event("ON", hh, mm, ss, speed);

    init_ui();

    while (1)
    {
        speed = get_speed();
        ds1307_read_time(&hh, &mm, &ss);

        /* events are captured on every screen */
        ekey = read_dkp(EDGE);
        new_event = check_event(ekey);
        if (new_event)
        {
            log_event(latest_event(), hh, mm, ss, speed);
        }

        /* UP and DOWN keys drive the screens */
        key = get_key();
        ui_run(key, new_event, hh, mm, ss, speed);
    }

}
