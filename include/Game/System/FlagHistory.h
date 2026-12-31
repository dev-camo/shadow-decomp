#ifndef GAME_SYSTEM_FLAGHISTORY_H
#define GAME_SYSTEM_FLAGHISTORY_H

#include "layout_check.h"

/* The current and previous samples of a flag. The PS2 release (SLUS-21261) calls the
 * empty constructor (0x3C2370) and Reset (0x3C2360) for each of the five status flags
 * and for the movement module's wall contact flag. Names and bool references inferred. */
struct FlagHistory {
    FlagHistory() {}

    /* The const reference explains why BeginStatusUpdate loads even its true and false
     * arguments from memory (USA (GUPE8P) 0x805E8278-0x805E827B). */
    void Set(const bool &value) {
        m_previous = m_current;
        m_current = value;
    }

    void Reset(const bool &value) {
        m_current = m_previous = value;
    }

    /* Both PS2 getters return an address. BkNinja and GunBigfoot read the byte there
     * after calling GetCurrent (0x3C1C00) or GetPrevious (0x560820). */
    const bool &GetCurrent() const {
        return m_current;
    }

    const bool &GetPrevious() const {
        return m_previous;
    }

    /* 0x0 */ bool m_current;
    /* 0x1 */ bool m_previous;
};
CHECK_SIZEOF(FlagHistory, 0x2);

#endif
