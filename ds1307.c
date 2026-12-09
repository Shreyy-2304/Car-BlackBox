#include "ds1307.h"
#include "i2c.h"

#define DS1307_WRITE   0xD0     /* address 0x68, write */
#define DS1307_READ    0xD1     /* address 0x68, read  */

void ds1307_write_time(unsigned char hh, unsigned char mm, unsigned char ss)
{
    /* all values are BCD, for example 12 is written as 0x12 */
    i2c_start();
    i2c_write(DS1307_WRITE);
    i2c_write(0x00);            /* start at register 0 (seconds) */
    i2c_write(ss & 0x7F);       /* bit 7 = 0 keeps the clock running */
    i2c_write(mm);
    i2c_write(hh & 0x3F);       /* bit 6 = 0 means 24 hour mode */
    i2c_stop();
}

void ds1307_read_time(unsigned char *hh, unsigned char *mm, unsigned char *ss)
{
    unsigned char sec, min, hour;

    i2c_start();
    i2c_write(DS1307_WRITE);
    i2c_write(0x00);            /* point to register 0 */
    i2c_rep_start();
    i2c_write(DS1307_READ);

    sec  = i2c_read(1);         /* ACK: more bytes follow */
    min  = i2c_read(1);
    hour = i2c_read(0);         /* NACK: this is the last byte */
    i2c_stop();

    *ss = sec & 0x7F;
    *mm = min;
    *hh = hour & 0x3F;
}

void init_ds1307(void)
{
    unsigned char sec;

    /* read the seconds register */
    i2c_start();
    i2c_write(DS1307_WRITE);
    i2c_write(0x00);
    i2c_rep_start();
    i2c_write(DS1307_READ);
    sec = i2c_read(0);
    i2c_stop();

    if (sec & 0x80)             /* bit 7 = 1 means the clock is stopped */
    {
        ds1307_write_time(0x10, 0x00, 0x00);    /* start at 10:00:00 */
    }
}
