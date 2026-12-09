#ifndef EVENTS_H
#define EVENTS_H

void init_events(void);
unsigned char check_event(unsigned char key);     /* returns 1 if a new event happened */
const char *latest_event(void);       /* 2-letter name of the latest event */

#endif