#ifndef GAME_STAGE_STATUS_HERODARKGAUGES_H
#define GAME_STAGE_STATUS_HERODARKGAUGES_H

#include <dolphin/types.h>
#include "layout_check.h"

/* The hero and the dark gauge (names inferred, see StageStatus.h). TGiHdGage shows them; Chaos
 * Control drains the hero gauge and Chaos Blast the dark one. In the PS2 release (SLUS-21261) the
 * number of a gauge is one byte, so it is an enumeration. */
class HeroDarkGauges {
  public:
    enum Kind { HERO, DARK };

    struct State {
        /* 0x0 */ s32 value;
        /* 0x4 */ s32 max;
        /* 0x8 */ s32 lockCount;

        /* Keeps value between 0 and max (an inline function, see its definition). */
        void Limit();
    };

    /* Take back one Lock and lock a gauge, which stops Add from changing it. */
    void Unlock(Kind kind);
    void Lock(Kind kind);
    /* Adds amount to a gauge and keeps it between 0 and its maximum. Does nothing when the gauge is
     * locked, when amount is above 0 and one of the two gauges is full, or when amount is not above
     * 0 and g_gameState.currentStage.IsStopped returns true. */
    void Add(Kind kind, int amount);
    /* Sets a gauge, locked or not, and keeps it between 0 and its maximum. */
    void Set(Kind kind, int value);
    /* The maximum of the hero gauge. Both have the same. */
    int GetMax() const;
    /* Empties and unlocks both gauges and sets their maximum. */
    void Reset(int max);

    /* 0x0 */ State m_states[2];
};
CHECK_SIZEOF(HeroDarkGauges, 0x18);

#endif
