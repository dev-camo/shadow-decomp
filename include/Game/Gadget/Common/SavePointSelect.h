#ifndef GAME_GADGET_COMMON_SAVEPOINTSELECT_H
#define GAME_GADGET_COMMON_SAVEPOINTSELECT_H

#include "Game/System/Callback.h"
#include "Game/System/Task.h"
#include "boost/function.hpp"
#include "boost/scoped_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace SavePointSelect {

/* SavePointSelect::SavePointSelectImpl (class name from the RTTI name of its draw callback's
 * binder): the 0x84-byte save point selection screen that the task owns. Defined in
 * SavePointSelect.cpp, the only file that uses its members. */
class SavePointSelectImpl;

/* SavePointSelect::Args (name from the RTTI name of the SAVEPOINT gadget's callback binder): the
 * argument of the task's two callbacks. The task builds it on the stack for each call. Only the
 * word at 0x0 is known; nothing reads past it. */
struct Args {
    /* Inferred, see SavePointSelectImpl::GetSelectedId in SavePointSelect.cpp. */
    Args(s32 id) : savePointId(id) {}

    /* The chosen save point; -1 for the cancel callback (name inferred). */
    /* 0x0 */ s32 savePointId;
};
CHECK_SIZEOF(Args, 0x4);

/* The type of the task's callbacks. */
typedef boost::function1<void, Args &> SelectCallback;

/* SavePointSelect::SavePointSelectTask (class name from RTTI): a 0x48-byte task that shows the save
 * point selection screen. Its constructor (0x80331114) runs Task's, creates the screen and stores
 * the name "SavePointSelectTask". Each update draws the screen; once the player has chosen a save
 * point it calls m_onSelect with that save point's id, and once the player has cancelled it calls
 * m_onCancel with -1, then finishes the task in both cases. */
class SavePointSelectTask : public Task {
  public:
    /* currentSavePoint is the id of the save point the player stands at (the SAVEPOINT gadget
     * passes its "priority" parameter); the screen starts on it and marks it. */
    SavePointSelectTask(Task *parent, int currentSavePoint);
    /* 0x80330FD8 */
    virtual ~SavePointSelectTask();
    /* 0x80330EAC */
    virtual void Update(float dt);

    /* 0x28 */ CallbackSlot<void, Args &> m_onSelect; /* name inferred */
    /* 0x34 */ CallbackSlot<void, Args &> m_onCancel; /* name inferred */
    /* 0x40 */ boost::scoped_ptr<SavePointSelectImpl> m_impl;
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF(SavePointSelectTask, 0x48);

/* Hooks called by the SAVEPOINT descriptor's hooks and query for the save point selection screen
 * (names and namespace placement inferred from bodies and callers in SavePoint.cpp). */

/* Returns the flag byte at 0x805F0C39 in USA (GUPE8P), which Initialize sets when the stage has
 * 5 to 8 save points and clears otherwise, and Finalize clears (behaviour from their bodies; the
 * result type is inferred). */
bool HasCheckpointFile();
/* Clears the flag byte that HasCheckpointFile returns (called by the SAVEPOINT descriptor's second
 * hook). */
void Finalize();
/* The work of the SAVEPOINT descriptor's first hook after its resource request: counts the stage's
 * save points, and when there are 5 to 8 of them requests the matching CHECKPOINT5 to CHECKPOINT8
 * CSD file and sets the flag byte that HasCheckpointFile returns (behaviour inferred from its
 * body). */
void Initialize();

} // namespace SavePointSelect

#endif
