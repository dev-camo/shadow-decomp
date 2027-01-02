/* PjsError::PadStatusChecker (file name inferred from the class). Of this file, the GameCube images
 * have only PadStatusChecker::GetState and the two pointers that it reads, and only in Japan
 * (GUPJ8P) and PAL (GUPP8P). The PS2 release (SLUS-21261) has the function that creates a checker
 * for a controller (0x64F760), the destructor (0x64F810) and Update (0x64F870), but neither
 * GetState nor the pointers. The Japanese PS2 release (SLPM-66166) has all of them from 0x6500B0
 * on, and the North American Xbox release has them from 0x549F0 on: there the creating function
 * keeps the new checker in s_firstChecker or, when that is in use, in s_secondChecker, and the
 * destructor clears the pointer again. */
#include "Game/Peripheral/PadStatusChecker.h"

#if !defined(VERSION_GUPE8P) && !defined(VERSION_SLUS_212_61)

using PjsError::PadStatusChecker;

static PadStatusChecker *s_firstChecker;
static PadStatusChecker *s_secondChecker;

int PjsError::PadStatusChecker::GetState() {
    int state = 0;

    if (s_firstChecker) {
        state |= s_firstChecker->m_state;
    }
    if (s_secondChecker) {
        state |= s_secondChecker->m_state;
    }
    return state;
}

#endif
