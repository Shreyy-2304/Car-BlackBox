#ifndef KEYPAD_H
#define KEYPAD_H

#define KEY_NONE         0
#define KEY_UP_SHORT     1
#define KEY_UP_LONG      2
#define KEY_DOWN_SHORT   3
#define KEY_DOWN_LONG    4

void init_keypad(void);
unsigned char get_key(void);

#endif