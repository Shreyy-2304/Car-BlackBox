#ifndef ADC_H
#define ADC_H

#include <xc.h>

#ifndef _XTAL_FREQ
#define _XTAL_FREQ 20000000
#endif

void init_adc(void);
unsigned short read_adc(void);

#endif