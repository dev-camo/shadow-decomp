#ifndef GAME_UNKBITFLAGS_80014E04_H
#define GAME_UNKBITFLAGS_80014E04_H

#include <dolphin/types.h>
#include "layout_check.h"

/* A word of flag bits addressed by bit number (placeholder name: the original class is unknown).
 * The game calls every member out of line; the copies the linker kept are the constructor at
 * 0x80014E04, Clear at 0x80014E10, Set at 0x80014E1C, Test at 0x80014E34 and Reset at 0x8006127C.
 * Method names are inferred from what those copies do. */
class UnkBitFlags_80014E04 {
  public:
    /* Clears every bit. */
    UnkBitFlags_80014E04();
    /* Starts with the given bits (0x8000AAEC; stores its argument). */
    explicit UnkBitFlags_80014E04(u32 bits);
    void Clear();
    /* Returns the object: the copy at 0x80014E1C leaves its address in r3, and EnemyBaseAI's
     * command handler reads the flags word through the result (0x8019E07C). */
    UnkBitFlags_80014E04 &Set(int bit);
    bool Test(int bit) const;
    void Reset(int bit);
    /* Copies the bits (0x8000B21C; the FireRing gadget assigns a flags object made with the value
     * constructor through it). */
    UnkBitFlags_80014E04 &operator=(const UnkBitFlags_80014E04 &other);

    /* 0x0 */ u32 m_bits;
};
CHECK_SIZEOF(UnkBitFlags_80014E04, 0x4);

#endif
