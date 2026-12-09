#ifndef TIMER_H
#define TIMER_H

extern volatile unsigned int ticks;      /* milliseconds, changed by the ISR */
extern volatile unsigned int seconds;    /* seconds, changed by the ISR */

void init_timer0(void);
unsigned int get_ticks(void);            /* milliseconds (wraps every 65 s) */
unsigned int get_seconds(void);          /* seconds (wraps every 18 hours) */

#endif