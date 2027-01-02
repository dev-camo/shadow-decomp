#ifndef GAME_MOTION_KEYFRAMESWAP_H
#define GAME_MOTION_KEYFRAMESWAP_H

#include <dolphin/types.h>

/* The key frame files are little-endian (KeyFrameFile.h). These functions reverse the byte order of
 * one value in place. The compiler expands every call, so their names are inferred. Endian.h has
 * the functions for the tables of the game's other files. The PS2 releases have neither these
 * functions nor those that use them. */

inline void SwapHalf(void *half) {
    u8 *bytes = static_cast<u8 *>(half);
    u8 first = bytes[0];
    bytes[0] = bytes[1];
    bytes[1] = first;
}

inline void SwapWord(void *word) {
    u8 *bytes = static_cast<u8 *>(word);
    u8 first = bytes[0];
    u8 third = bytes[2];
    bytes[0] = bytes[3];
    bytes[3] = first;
    bytes[2] = bytes[1];
    bytes[1] = third;
}

#endif
