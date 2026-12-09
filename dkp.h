#ifndef DKP_H
#define DKP_H

#include <xc.h>
#define _XTAL_FREQ 20000000

#define LEVEL 1
#define EDGE 0

#define SW1 0x3E
#define SW2 0x3D
#define SW3 0x3B
#define SW4 0x37
#define SW5 0x2F
#define SW6 0x1F

void init_dkp(void);
char read_dkp(char trigger);

#endif

