#ifndef GAME_TPERFOMANCE_H
#define GAME_TPERFOMANCE_H

#include "Game/RsFramework.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* GameSystem stores the measured frame time in seconds, or the fixed time when set,
 * without applying the limits used for task updates. This is the only access in the
 * GameCube releases. The name is inferred. */
extern float g_unclampedFrameTime;

/* The two timing records that RenderStart and RenderStop update (placeholder name after their
 * address in USA (GUPE8P)). That they belong to Game/TPerfomance.cpp is inferred: the PS2 release
 * (SLUS-21261) has them at 0x9CFB80, directly in front of the unclamped frame time (0x9CFBC0). */
struct UnkTiming_80573B78 {
    /* Start stores the time and Stop the time elapsed since then (names inferred). The PS2 release
     * (SLUS-21261) has a copy of each, at 0x301250 and 0x301280. */
    void Start() {
        m_startTime = RsMicroTimer();
    }
    void Stop() {
        m_elapsedTime = RsMicroTimer() - m_startTime;
    }

    /* Both in microseconds (names inferred). */
    /* 0x00 */ s64 m_elapsedTime;
    /* 0x08 */ s64 m_startTime;
    /* 0x10 */ u8 field_0x10[0x20 - 0x10];
};
CHECK_SIZEOF(UnkTiming_80573B78, 0x20);

extern UnkTiming_80573B78 lbl_80573B78[2];

extern "C" {
/* Start and stop the timing record index (USA (GUPE8P) 0x801CFFDC and 0x801CFEEC). Neither checks
 * index; the table has two records (0 and 1), and the callers pass 0. Both are inline (inferred):
 * the only copy of each stands right behind the one function that calls it, and the PS2 release
 * expands both in RenderStart's Update (0x301170). */
inline void fn_801CFFDC(int index) {
    lbl_80573B78[index].Start();
}
inline void fn_801CFEEC(int index) {
    lbl_80573B78[index].Stop();
}
}

#endif
