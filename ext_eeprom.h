#ifndef EXT_EEPROM_H
#define EXT_EEPROM_H

/* len must be 8 or less, and must not cross an 8-byte boundary */
void ext_eeprom_write(unsigned char addr, unsigned char *data, unsigned char len);
void ext_eeprom_read(unsigned char addr, unsigned char *data, unsigned char len);

#endif