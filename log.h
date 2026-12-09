#ifndef LOG_H
#define LOG_H

#define MAX_LOG       10
#define REC_SIZE      8
#define HEADER_ADDR   0
#define LOG_START     8

void init_log(void);
void log_event(const char *name, unsigned char hh, unsigned char mm,
               unsigned char ss, unsigned char speed);
unsigned char log_count(void);
void log_read(unsigned char index, unsigned char *rec);   /* index 0 = oldest */
void log_clear(void);
void log_format(unsigned char index, unsigned char *rec, char *buf);
void log_download(void);

#endif