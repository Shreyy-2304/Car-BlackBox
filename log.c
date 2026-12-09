#include "log.h"
#include "ext_eeprom.h"
#include "uart.h"

static unsigned char next = 0;      /* where the next record goes */
static unsigned char count = 0;     /* how many records are stored */

void init_log(void)
{
    unsigned char hdr[2];

    ext_eeprom_read(HEADER_ADDR, hdr, 2);
    next  = hdr[0];
    count = hdr[1];

    if (next >= MAX_LOG || count > MAX_LOG)    /* new chip (0xFF) or bad data */
    {
        next = 0;
        count = 0;
    }
}

void log_event(const char *name, unsigned char hh, unsigned char mm,
               unsigned char ss, unsigned char speed)
{
    unsigned char rec[REC_SIZE];
    unsigned char hdr[2];

    rec[0] = name[0];
    rec[1] = name[1];
    rec[2] = hh;
    rec[3] = mm;
    rec[4] = ss;
    rec[5] = speed;
    rec[6] = 0;
    rec[7] = 0;

    ext_eeprom_write(LOG_START + next * REC_SIZE, rec, REC_SIZE);

    next = (next + 1) % MAX_LOG;        /* go to the next slot, and wrap */
    if (count < MAX_LOG)
        count++;

    hdr[0] = next;                      /* save the header, so a reset keeps the log */
    hdr[1] = count;
    ext_eeprom_write(HEADER_ADDR, hdr, 2);
}

unsigned char log_count(void)
{
    return count;
}

void log_read(unsigned char index, unsigned char *rec)
{
    unsigned char pos;

    if (count < MAX_LOG)
        pos = index;                    /* log not full: oldest is slot 0 */
    else
        pos = (next + index) % MAX_LOG; /* log full: oldest is at "next" */

    ext_eeprom_read(LOG_START + pos * REC_SIZE, rec, REC_SIZE);
}

void log_clear(void)
{
    unsigned char hdr[2] = {0, 0};

    next = 0;
    count = 0;
    ext_eeprom_write(HEADER_ADDR, hdr, 2);
}

/* makes the text "0 ON 10:00:07 40" (buf must hold 17 characters) */
void log_format(unsigned char index, unsigned char *rec, char *buf)
{
    buf[0]  = index + '0';
    buf[1]  = ' ';
    buf[2]  = rec[0];
    buf[3]  = rec[1];
    buf[4]  = ' ';
    buf[5]  = (rec[2] >> 4) + '0';
    buf[6]  = (rec[2] & 0x0F) + '0';
    buf[7]  = ':';
    buf[8]  = (rec[3] >> 4) + '0';
    buf[9]  = (rec[3] & 0x0F) + '0';
    buf[10] = ':';
    buf[11] = (rec[4] >> 4) + '0';
    buf[12] = (rec[4] & 0x0F) + '0';
    buf[13] = ' ';
    buf[14] = (rec[5] / 10) + '0';
    buf[15] = (rec[5] % 10) + '0';
    buf[16] = '\0';
}

void log_download(void)
{
    unsigned char i;
    unsigned char rec[REC_SIZE];
    char line[17];

    uart_print("# EV TIME     SP\r\n");
    for (i = 0; i < count; i++)
    {
        log_read(i, rec);                  /* index 0 is the oldest */
        log_format(i, rec, line);
        uart_print(line);
        uart_print("\r\n");
    }
}
