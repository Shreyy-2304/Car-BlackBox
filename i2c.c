#include "i2c.h"

static void i2c_wait(void)
{
    /* wait until the I2C part is idle */
    while ((SSPCON2 & 0x1F) || (SSPSTAT & 0x04));
}

void init_i2c(void)
{
    TRISC3 = 1;             /* SCL and SDA must be set as inputs */
    TRISC4 = 1;

    SSPCON  = 0x28;         /* I2C master mode, I2C ON */
    SSPCON2 = 0x00;
    SSPSTAT = 0x80;         /* standard speed (100 kHz) */
    SSPADD  = 49;           /* 20 MHz / (4 x 100 kHz) - 1 = 49 */
}

void i2c_start(void)
{
    i2c_wait();
    SEN = 1;
    while (SEN);
}

void i2c_rep_start(void)
{
    i2c_wait();
    RSEN = 1;
    while (RSEN);
}

void i2c_stop(void)
{
    i2c_wait();
    PEN = 1;
    while (PEN);
}

unsigned char i2c_write(unsigned char data)
{
    i2c_wait();
    SSPBUF = data;
    i2c_wait();
    return ACKSTAT;         /* 0 = the chip answered */
}

unsigned char i2c_read(unsigned char ack)
{
    unsigned char data;

    i2c_wait();
    RCEN = 1;
    while (!(SSPSTAT & 0x01));     /* wait until a byte arrives */
    data = SSPBUF;

    i2c_wait();
    ACKDT = (ack == 0);     /* 0 = send ACK, 1 = send NACK */
    ACKEN = 1;
    while (ACKEN);

    return data;
}