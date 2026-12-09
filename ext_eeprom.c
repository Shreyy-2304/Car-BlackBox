#include "ext_eeprom.h"
#include "i2c.h"

#define EEPROM_WRITE   0xA0
#define EEPROM_READ    0xA1

void ext_eeprom_write(unsigned char addr, unsigned char *data, unsigned char len)
{
    unsigned char i;
    unsigned char ack;
    unsigned char tries = 200;

    i2c_start();
    i2c_write(EEPROM_WRITE);
    i2c_write(addr);                    /* where to start writing */
    for (i = 0; i < len; i++)
    {
        i2c_write(data[i]);
    }
    i2c_stop();

    /* the chip is busy saving for about 5 ms, so ask until it answers */
    do
    {
        i2c_start();
        ack = i2c_write(EEPROM_WRITE);  /* 0 = chip answered, it is ready */
        i2c_stop();
    } while (ack && --tries);
}

void ext_eeprom_read(unsigned char addr, unsigned char *data, unsigned char len)
{
    unsigned char i;

    i2c_start();
    i2c_write(EEPROM_WRITE);
    i2c_write(addr);                    /* point to the address */
    i2c_rep_start();
    i2c_write(EEPROM_READ);

    for (i = 0; i < len; i++)
    {
        data[i] = i2c_read(i != (len - 1));   /* ACK each byte, NACK the last */
    }
    i2c_stop();
}
