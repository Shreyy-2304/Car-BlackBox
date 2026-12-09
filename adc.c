#include "adc.h"

void init_adc(void)
{
    ADCON1 = 0x8E;          /* result right-aligned, only AN0 is analog */
    TRISA0 = 1;             /* RA0 as input */
    ADCON0 = 0x81;          /* clock Fosc/32, channel AN0, ADC ON */
}

unsigned short read_adc(void)
{
    __delay_us(20);         /* let the input settle */
    GO_nDONE = 1;           /* start the conversion */
    while (GO_nDONE);       /* wait until it finishes */

    return ((ADRESH << 8) | ADRESL);    /* 10-bit result, 0 to 1023 */
}
