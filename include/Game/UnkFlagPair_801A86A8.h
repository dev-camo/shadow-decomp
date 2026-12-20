#ifndef GAME_UNKFLAGPAIR_801A86A8_H
#define GAME_UNKFLAGPAIR_801A86A8_H

#include "layout_check.h"

/* A flag and its value before the last update (placeholder name after fn_801A86A8, USA
 * (GUPE8P), which updates EnemyStatusCommon's five pairs each frame). Set and Reset (name
 * inferred; stores the value in both flags) take the new value by reference: the original loads
 * constant arguments from .sdata bytes (0x805E81D0 in Game/fn_801A54E8.cpp and
 * 0x805E8278-0x805E827B in Game/EnemyStatusCommon.cpp, USA) instead of forming them in registers,
 * and Set evaluates the new value before copying the current one. */
struct UnkFlagPair_801A86A8 {
    void Set(const bool &value) {
        m_previous = m_current;
        m_current = value;
    }

    void Reset(const bool &value) {
        m_current = m_previous = value;
    }

    /* 0x0 */ bool m_current;
    /* 0x1 */ bool m_previous;
};
CHECK_SIZEOF(UnkFlagPair_801A86A8, 0x2);

#endif
