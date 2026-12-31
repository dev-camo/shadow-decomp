#ifndef GAME_SYSTEM_TPERFOMANCE_H
#define GAME_SYSTEM_TPERFOMANCE_H

#include "Game/System/RsFramework.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* GameSystem stores the measured frame time in seconds, or the fixed time when set,
 * without applying the limits used for task updates. This is the only access in the
 * GameCube releases. The name is inferred. */
extern float g_unclampedFrameTime;

/* Measures how long the rendering of a frame takes (all names inferred). Nothing in the releases
 * reads the result. That the two timers belong to TPerfomance.cpp is inferred as well: the PS2
 * release (SLUS-21261) has them at 0x9CFB80, directly in front of the unclamped frame time
 * (0x9CFBC0). */
struct RenderTimer {
    /* The PS2 release has a copy of each function, at 0x301250 and 0x301280. */
    void Start() {
        m_startTime = RsMicroTimer();
    }
    void Stop() {
        m_elapsedTime = RsMicroTimer() - m_startTime;
    }

    /* Both in microseconds. */
    /* 0x00 */ s64 m_elapsedTime;
    /* 0x08 */ s64 m_startTime;
    /* 0x10 */ u8 field_0x10[0x20 - 0x10];
};
CHECK_SIZEOF(RenderTimer, 0x20);

extern RenderTimer g_renderTimers[2];

/* Start and stop one of the timers (USA (GUPE8P) 0x801CFFDC and 0x801CFEEC). RenderStart and
 * RenderStop use the first one, and nothing uses the second. Both functions are inline (inferred):
 * the only copy of each stands right behind the one function that calls it, and the PS2 release
 * expands both in RenderStart's Update (0x301170). */
inline void StartRenderTimer(int index) {
    g_renderTimers[index].Start();
}
inline void StopRenderTimer(int index) {
    g_renderTimers[index].Stop();
}

#endif
