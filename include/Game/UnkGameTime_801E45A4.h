#ifndef GAME_UNKGAMETIME_801E45A4_H
#define GAME_UNKGAMETIME_801E45A4_H

#include <dolphin/types.h>
#include "layout_check.h"

/* A 0xC-byte time (placeholder name after its lowest function; the original class and member
 * names are unknown, the layout and signedness come from the bodies). */
class UnkGameTime_801E45A4 {
  public:
    /* Zeroes every member (0x801E46E4 in the USA release). */
    UnkGameTime_801E45A4();
    /* Stores seconds in m_totalSeconds and splits it into minutes, seconds and centiseconds
     * (0x801E4678; requires finite seconds whose truncated value fits in s32; native fctiwz
     * conversion without a range check). */
    UnkGameTime_801E45A4(float seconds);
    /* Stores minutes, seconds and centiseconds and computes m_totalSeconds (0x801E460C). */
    UnkGameTime_801E45A4(s8 minutes, s8 seconds, s8 centiseconds);

    /* Splits seconds into minutes, seconds and centiseconds without updating m_totalSeconds
     * (same requirements as UnkGameTime_801E45A4(float)). */
    void fn_801E45A4(float seconds);

    /* Copies m_totalSeconds and splits it again instead of copying the other members. The
     * operator is inferred: the copy assignment that the compiler generates for
     * UnkPart_801E5684 (0x801E5540) and the assignment of a temporary in
     * UnkObject_800BB74C::fn_801E51E4 (0x801E527C) both copy the float alone and then call
     * fn_801E45A4 with the stored value. No out-of-line copy of it exists. Measured
     * alternative: with the two sites written out and a user-defined assignment for
     * UnkPart_801E5684, the compiler expands the record's generated assignment into its caller,
     * unlike the original. Like fn_801E45A4, it requires other.m_totalSeconds to be finite with a
     * truncated value that fits in s32. */
    UnkGameTime_801E45A4 &operator=(const UnkGameTime_801E45A4 &other) {
        m_totalSeconds = other.m_totalSeconds;
        fn_801E45A4(m_totalSeconds);
        return *this;
    }

    /* 0x0 */ s32 m_minutes;
    /* 0x4 */ s8 m_seconds;
    /* 0x5 */ s8 m_centiseconds;
    /* 0x8 */ float m_totalSeconds;
};
CHECK_SIZEOF(UnkGameTime_801E45A4, 0xC);

/* A 0x40-byte text buffer holding the build date and time (placeholder name, after its
 * constructor; the size is that of the static object in the game-data file). The constructor
 * (USA (GUPE8P) 0x801E4700) formats the per-region date and time strings into m_text (20
 * characters and the terminator). The game-data file constructs the only one as the static
 * object of a singleton, which is what makes that function the constructor. */
class UnkBuildDate_801E4700 {
  public:
    UnkBuildDate_801E4700();

    /* 0x00 */ char m_text[0x40];
};
CHECK_SIZEOF(UnkBuildDate_801E4700, 0x40);

#endif
