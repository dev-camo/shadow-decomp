#ifndef GAME_UNKBITFLAGS_80014E04_H
#define GAME_UNKBITFLAGS_80014E04_H

#include <dolphin/types.h>
#include "layout_check.h"

/* A word of flag bits addressed by bit number (placeholder name: the original class is unknown).
 * The game calls every member out of line; the copies the linker kept are the default constructor
 * at 0x80014E04, the value constructor at 0x8000AAEC, the assignment at 0x8000B21C, Clear at
 * 0x80014E10, Set at 0x80014E1C, Test at 0x80014E34, Reset at 0x8006127C and the copy constructor
 * at 0x801C7E80. Method names are inferred from what those copies do. */
class UnkBitFlags_80014E04 {
  public:
    /* Clears every bit. */
    UnkBitFlags_80014E04();
    /* Starts with the given bits (0x8000AAEC; stores its argument). */
    explicit UnkBitFlags_80014E04(u32 bits);
    /* Copies the bits (defined in Game/SetCameraDataManager.cpp, which holds the copy at
     * 0x801C7E80; the camera set-data entry's copy constructor at 0x801C80A4 calls it for the
     * flags at 0x10). */
    UnkBitFlags_80014E04(const UnkBitFlags_80014E04 &other);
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
