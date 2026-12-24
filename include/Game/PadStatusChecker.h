#ifndef GAME_PADSTATUSCHECKER_H
#define GAME_PADSTATUSCHECKER_H

#include <dolphin/types.h>
#include "layout_check.h"
#include "Game/Task.h"

namespace PjsError {

/* A task that watches one controller. The class's and the namespace's names are from the RTTI of
 * the PS2 release (SLUS-21261), where Update (0x64F870) shows a message about the controller and
 * keeps m_state at 1 meanwhile. The GameCube images have none of the class's functions, and nothing
 * in them creates such a task. Member names are inferred. */
class PadStatusChecker : public Task {
  public:
    PadStatusChecker(Task *parent, s32 pad);
    virtual ~PadStatusChecker();
    virtual void Update(float dt);

    /* 0x28 */ s32 m_pad;
    /* 0x2C */ s32 m_state;
};
CHECK_SIZEOF(PadStatusChecker, 0x30);

} // namespace PjsError

#if !defined(VERSION_GUPE8P)
/* Returns 1 while one of the two checkers shows its message, else 0. Only Japan (GUPJ8P)
 * (0x80342284) and PAL (GUPP8P) (0x80342AB0) have this function. */
extern "C" int fn_80342284(void);
#endif

#endif
