#ifndef GAME_UNKFLAGPAIR_801A86A8_H
#define GAME_UNKFLAGPAIR_801A86A8_H

#include "layout_check.h"

/* A flag and its value before the last update (placeholder name after fn_801A86A8, USA
 * (GUPE8P), which updates four of EnemyStatusCommon's five pairs each frame). Set and Reset (name
 * inferred; stores the value in both flags) take the new value by reference: the original loads
 * constant arguments from .sdata bytes (0x805E81D0 in Game/fn_801A54E8.cpp, 0x805E8278-0x805E827B
 * in Game/EnemyStatusCommon.cpp and 0x805E76E8-0x805E76EC in Game/BkSoldier.cpp, USA) instead of
 * forming them in registers, and Set evaluates the new value before copying the current one. */
struct UnkFlagPair_801A86A8 {
    void Set(const bool &value) {
        m_previous = m_current;
        m_current = value;
    }

    void Reset(const bool &value) {
        m_current = m_previous = value;
    }

    /* Matching workaround: inferred inline getters, companions of Set and Reset.
     * EnemyStatusCommon's accessors read their pairs through them; the call in each accessor's body
     * keeps MWCC from expanding the accessor in BkNinja's and GunBigfoot's fn_8017B748 and
     * fn_8017B770, which call it out of line in the original. Revisit if the original type is
     * identified. */
    bool GetCurrent() const {
        return m_current;
    }

    bool GetPrevious() const {
        return m_previous;
    }

    /* 0x0 */ bool m_current;
    /* 0x1 */ bool m_previous;
};
CHECK_SIZEOF(UnkFlagPair_801A86A8, 0x2);

#endif
