#ifndef GAME_SYSTEM_ALIGNUP_H
#define GAME_SYSTEM_ALIGNUP_H

#include <dolphin/types.h>

/* Rounds a size or an address up to a multiple of align, which is a power of two (name inferred).
 * That it is a template is inferred too: the PS2 release (SLUS-21261) has three copies of it
 * (0x290530, 0x2FFD00 and 0x65DD70), and the first two are called from more than one file each. It
 * must not be inline: this compiler would expand the calls, which the original keeps. */
template <typename T> T AlignUp(T value, u32 align) {
    return (value + (align - 1)) & ~(align - 1);
}

#endif
