#ifndef GAME_ADVERTISE_MENUSETTINGS_H
#define GAME_ADVERTISE_MENUSETTINGS_H

#include <cstring>

namespace AdvReal {

/* The selections of a menu: the values being edited and the values last shown. The option, title
 * and select menus keep theirs for the whole game (the first two open again on the last selection),
 * the battle menu while it is open. A template because the four menus have copies of the same
 * functions for records of different sizes: the option menu those of the constructor, Reset,
 * Commit, Cancel and Get (USA (GUPE8P) 0x802B9EBC, 0x802B9EEC, 0x802B8F14, 0x802B95D4 and
 * 0x802B9D1C). The North American Xbox release also has a copy of the title menu's IsChanged
 * (0x292AE0). MenuSettings, RequestRedraw and all other names are inferred. */
template <class T> class MenuSettings {
  public:
    MenuSettings() {
        Reset();
    }

    /* Clears the values, commits them and forgets the state to return to. */
    void Reset() {
        memset(&m_current, 0, sizeof(T));
        Commit();
        m_returnState = -1;
    }

    /* The menu now shows the values being edited. */
    void Commit() {
        m_committed = m_current;
        m_redraw = false;
    }

    /* Goes back to the values shown. */
    void Cancel() {
        m_current = m_committed;
        m_redraw = false;
    }

    T &Get() {
        return m_current;
    }

    /* Has the menu drawn anew. Matching workaround: an inferred inline member (name inferred). The
     * function that starts a state in each menu uses it (ChangeState in AdvRealOption.cpp,
     * AdvRealBattleMode.cpp, AdvRealTitle.cpp and AdvRealSelectMode.cpp) and stays a call at all
     * 28 places (USA 0x802B8EFC, for example), although the compiler expands functions of that size
     * unless they contain a call that could be expanded as well. Revisit when a release with a copy
     * turns up. */
    void RequestRedraw() {
        m_redraw = true;
    }

    /* Whether the menu has to be drawn anew. */
    bool IsChanged() const {
        if (m_redraw) {
            return true;
        }
        return memcmp(&m_current, &m_committed, sizeof(T)) != 0;
    }

    /* 0x0 */ T m_current;
    T m_committed;
    bool m_redraw; /* set when the menu changes state */
    /* The state of the menu's phase to start with when the phase is entered again (-1: none). Only
     * the title menu reads it. */
    int m_returnState;
};

} // namespace AdvReal

#endif
