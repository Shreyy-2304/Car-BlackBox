#ifndef I2C_H
#define I2C_H

#include <xc.h>

void init_i2c(void);
void i2c_start(void);
void i2c_rep_start(void);
void i2c_stop(void);
unsigned char i2c_write(unsigned char data);   /* returns 0 if the chip said ACK */
unsigned char i2c_read(unsigned char ack);     /* ack = 1 sends ACK, 0 sends NACK */

#endif