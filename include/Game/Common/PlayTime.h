#ifndef GAME_COMMON_PLAYTIME_H
#define GAME_COMMON_PLAYTIME_H

#include <dolphin/types.h>
#include "layout_check.h"

/* A time in seconds together with its minutes, seconds and centiseconds: the time of a stage in the
 * display, the result and the save data. The names of the class, its members and its functions are
 * inferred; the layout and signedness come from the bodies. Addresses in this header are USA
 * (GUPE8P) ones. */
class PlayTime {
  public:
    /* Zeroes every member (0x801E46E4). */
    PlayTime();
    /* Stores seconds in m_totalSeconds and splits it into minutes, seconds and centiseconds
     * (0x801E4678; requires finite seconds whose truncated value fits in s32; native fctiwz
     * conversion without a range check). */
    PlayTime(float seconds);
    /* Stores minutes, seconds and centiseconds and computes m_totalSeconds (0x801E460C). */
    PlayTime(s8 minutes, s8 seconds, s8 centiseconds);

    /* Zeroes every member. */
    void Clear();
    /* Splits seconds into minutes, seconds and centiseconds without updating m_totalSeconds (same
     * requirements as PlayTime(float)). */
    void Split(float seconds);

    /* Copies m_totalSeconds and splits it again instead of copying the other members. The operator
     * is inferred: the copy assignment that the compiler generates for MissionRecord (0x801E5540)
     * and the assignment of a temporary in SaveData::Init (0x801E527C) both copy the float alone
     * and then call Split with the stored value. No out-of-line copy of it exists. Measured
     * alternative: with the two sites written out and a user-defined assignment for MissionRecord,
     * the compiler expands the record's generated assignment into its caller, unlike the original.
     * Like Split, it requires other.m_totalSeconds to be finite with a truncated value that fits in
     * s32. */
    PlayTime &operator=(const PlayTime &other) {
        m_totalSeconds = other.m_totalSeconds;
        Split(m_totalSeconds);
        return *this;
    }

    /* 0x0 */ s32 m_minutes;
    /* 0x4 */ s8 m_seconds;
    /* 0x5 */ s8 m_centiseconds;
    /* 0x8 */ float m_totalSeconds;
};
CHECK_SIZEOF(PlayTime, 0xC);

/* The date and time of the build as a text, for example "Oct 10 2005 23:48:24" (names inferred).
 * The constructor (0x801E4700) writes the date and the time of the release into m_text: 20
 * characters and the terminator. Nothing in the GameCube releases reads the text. The only object
 * is the static one of a singleton, whose Instance is called at the start of the game
 * (SystemModeManager.cpp); that is what makes the function a constructor and gives the size. */
class BuildDate {
  public:
    BuildDate();

    /* 0x00 */ char m_text[0x40];
};
CHECK_SIZEOF(BuildDate, 0x40);

#endif
