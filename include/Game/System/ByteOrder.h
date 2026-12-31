#ifndef GAME_SYSTEM_BYTEORDER_H
#define GAME_SYSTEM_BYTEORDER_H

/* The game's files are little-endian. These functions reverse the byte order of their data in place
 * (all names, also that of the file, are inferred). */

/* Swaps count records, which lie one behind the other from data on. format has a letter for each
 * value of a record: 'c' or 'C' for a byte, 's' or 'S' for 16 bits and 'i', 'I', 'f', 'F', 'x' or
 * 'X' for 32 bits. Other characters are ignored. A value begins at the next address that is a
 * multiple of its size. */
void SwapRecords(void *data, const char *format, int count);
/* Swap every 16-bit or 32-bit value in the size bytes at data, also a last one that begins in them
 * and ends behind them. */
void SwapHalfwords(void *data, int size);
void SwapWords(void *data, int size);

#endif
