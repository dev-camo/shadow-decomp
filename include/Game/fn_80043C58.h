#ifndef GAME_FN_80043C58_H
#define GAME_FN_80043C58_H

/* The game's byte-order helpers (placeholder names), which reverse the byte order of data in
 * place. Defined in Game/fn_80043C58.cpp. */
extern "C" {
/* Swaps count records at data, each laid out by format: 'c'/'C' skips a byte, 's'/'S' swaps the
 * next 2-byte-aligned 16-bit value and 'i'/'I', 'f'/'F' and 'x'/'X' swap the next 4-byte-aligned
 * 32-bit value; other characters are ignored (behaviour from its body). The records follow each
 * other with no padding beyond that alignment. */
void fn_80043C58(void *data, const char *format, int count);
/* Reverses the byte order of each 16-bit value in the size bytes at data (size rounded up to whole
 * values; nothing when size is not positive). */
void fn_80043CE4(void *data, int size);
/* Reverses the byte order of each 32-bit word in the size bytes at data (size rounded up to whole
 * words; nothing when size is not positive). */
void fn_80043D0C(void *data, int size);
}

#endif
