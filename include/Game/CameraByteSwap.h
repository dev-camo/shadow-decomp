#ifndef GAME_CAMERA_BYTE_SWAP_H
#define GAME_CAMERA_BYTE_SWAP_H

#include <dolphin/types.h>

struct UnkCameraMotion_80011244;

extern "C" {
/* Converts the motion chunk header, its track headers, and its track keys from little-endian to
 * big-endian (behaviour from its body). */
void fn_80011244(struct UnkCameraMotion_80011244 *motion);
}

/* Reverses the byte order of the halfword at half. */
static inline void SwapHalf(void *half) {
    u8 *bytes = static_cast<u8 *>(half);
    u8 first = bytes[0];
    bytes[0] = bytes[1];
    bytes[1] = first;
}

/* Reverses the byte order of the word at word. */
static inline void SwapWord(void *word) {
    u8 *bytes = static_cast<u8 *>(word);
    u8 first = bytes[0];
    u8 third = bytes[2];
    bytes[0] = bytes[3];
    bytes[3] = first;
    bytes[2] = bytes[1];
    bytes[1] = third;
}

#endif
