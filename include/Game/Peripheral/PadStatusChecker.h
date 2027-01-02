#ifndef GAME_PERIPHERAL_PADSTATUSCHECKER_H
#define GAME_PERIPHERAL_PADSTATUSCHECKER_H

#include <dolphin/types.h>
#include "layout_check.h"
#include "Game/System/Task.h"

namespace PjsError {

/* A task that watches one controller. The class's and the namespace's names are from the RTTI of
 * the PS2 release (SLUS-21261), where Update (0x64F870) shows a message about the controller and
 * keeps m_state at 1 meanwhile. The GameCube images have no constructor, destructor, or Update for
 * the class, and nothing in them creates such a task; USA (GUPE8P) omits the unit altogether,
 * while Japan (GUPJ8P) and PAL (GUPP8P) include GetState. Member names are inferred. */
class PadStatusChecker : public Task {
  public:
    PadStatusChecker(Task *parent, s32 pad);
    virtual ~PadStatusChecker();
    virtual void Update(float dt);

#if !defined(VERSION_GUPE8P) && !defined(VERSION_SLUS_212_61)
    /* Returns the bitwise OR of m_state across the active checkers (1 while one of the two checkers
     * shows its message, else 0; name and static-member placement inferred). Not in the USA
     * versions: on the GameCube only Japan (GUPJ8P) (0x80342284) and PAL (GUPP8P) (0x80342AB0) have
     * this function; the North American Xbox release (0x54A30, taking no arguments and using no
     * incoming this pointer) and Japanese PS2 release (SLPM-66166, 0x6500B0) share the same
     * body. */
    static int GetState();
#endif

    /* 0x28 */ s32 m_pad;
    /* 0x2C */ s32 m_state;
};
CHECK_SIZEOF(PadStatusChecker, 0x30);

} // namespace PjsError

#endif
