#ifndef DS1307_H
#define DS1307_H

void init_ds1307(void);
void ds1307_read_time(unsigned char *hh, unsigned char *mm, unsigned char *ss);
void ds1307_write_time(unsigned char hh, unsigned char mm, unsigned char ss);

#endif