#ifndef UI_H
#define UI_H

void init_ui(void);

/* key       : result of get_key()
 * new_event : 1 if an event was captured in this loop
 * hh mm ss  : time from the RTC, in BCD
 * speed     : 0 to 99                                    */
void ui_run(unsigned char key, unsigned char new_event,
            unsigned char hh, unsigned char mm, unsigned char ss,
            unsigned char speed);

#endif