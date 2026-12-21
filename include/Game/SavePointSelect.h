#ifndef GAME_SAVEPOINTSELECT_H
#define GAME_SAVEPOINTSELECT_H

#include "Game/Task.h"
#include "boost/function.hpp"
#include "boost/scoped_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace SavePointSelect {

/* SavePointSelect::SavePointSelectImpl (class name from the RTTI name of its draw callback's
 * binder): the 0x84-byte checkpoint selection screen that the task owns. Defined in
 * Game/SavePointSelect.cpp, the only file that uses its members. */
class SavePointSelectImpl;

/* SavePointSelect::Args (name from the RTTI name of the SAVEPOINT gadget's callback binder): the
 * argument of the task's two callbacks. The task builds it on the stack and passes the id of the
 * chosen checkpoint to the select callback and -1 to the cancel callback. Only the word at 0x0 is
 * known; nothing reads past it. */
struct Args {
    /* Inferred, see SavePointSelectImpl::GetSelectedId in Game/SavePointSelect.cpp. */
    Args(s32 id) : field_0x0(id) {}

    /* 0x0 */ s32 field_0x0;
};
CHECK_SIZEOF(Args, 0x4);

/* The type of the task's callbacks. */
typedef boost::function1<void, Args &> SelectCallback;

/* Wrapper around a SelectCallback (placeholder name after its constructor at USA (GUPE8P)
 * 0x80331190). It has the shape of UnkCameraCallback_80009D58 in CameraModeUser.h and
 * UnkRenderDrawCallback_80062CD0 in Render.h: its destructor passes -1 to boost::function1's
 * destructor, so the function is a member, not a base. */
class UnkSelectCallback_80331190 {
  public:
    UnkSelectCallback_80331190() {}
    ~UnkSelectCallback_80331190() {}

    /* Assigns callback to the member and returns the slot (out-of-line copy in Game/SavePoint.cpp:
     * USA (GUPE8P) 0x8011806C, Japan (GUPJ8P) 0x80118418, PAL (GUPP8P) 0x80118454, 0x30 bytes;
     * same pattern as UnkCallbackSlot_800D0B64::operator= in GadgetCharCollision.h). */
    UnkSelectCallback_80331190 &operator=(const SelectCallback &callback) {
        m_callback = callback;
        return *this;
    }

    /* Check and dispatch helpers (names inferred). */
    bool IsEmpty() const {
        return m_callback.empty();
    }

    void Invoke(Args &args) {
        if (!m_callback.empty()) {
            m_callback(args);
        }
    }

    /* 0x0 */ SelectCallback m_callback;
};
CHECK_SIZEOF(UnkSelectCallback_80331190, 0xC);

/* SavePointSelect::SavePointSelectTask (class name from RTTI): a 0x48-byte task that shows the
 * checkpoint selection screen. Its constructor (0x80331114) runs Task's, creates the screen and
 * stores the name "SavePointSelectTask". Each update draws the screen; once the player has chosen
 * a checkpoint it calls m_onSelect with that checkpoint's id, and once the player has cancelled it
 * calls m_onCancel with -1, then finishes the task in both cases. */
class SavePointSelectTask : public Task {
  public:
    /* currentCheckpoint is the id of the checkpoint the player stands at (the SAVEPOINT gadget
     * passes its "priority" parameter); the screen starts on it and marks it. */
    SavePointSelectTask(Task *parent, int currentCheckpoint);
    /* 0x80330FD8 */
    virtual ~SavePointSelectTask();
    /* 0x80330EAC */
    virtual void Update(float dt);

    /* 0x28 */ UnkSelectCallback_80331190 m_onSelect; /* name inferred */
    /* 0x34 */ UnkSelectCallback_80331190 m_onCancel; /* name inferred */
    /* 0x40 */ boost::scoped_ptr<SavePointSelectImpl> m_impl;
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF(SavePointSelectTask, 0x48);

} // namespace SavePointSelect

extern "C" {
/* Returns the flag byte at 0x805F0C39 in USA (GUPE8P), which fn_80330CC4 sets when the stage has
 * 5 to 8 checkpoints and clears otherwise, and fn_80330CB8 clears (behaviour from their bodies;
 * the result type is inferred). */
bool fn_80330CB0(void);
/* Clears the flag byte that fn_80330CB0 returns (the SAVEPOINT descriptor's second hook). */
void fn_80330CB8(void);
/* The work of the SAVEPOINT descriptor's first hook after its resource request: counts the
 * stage's checkpoints, and when there are 5 to 8 of them requests the matching CHECKPOINT5 to
 * CHECKPOINT8 CSD file and sets the flag byte that fn_80330CB0 returns (behaviour inferred from
 * its body). */
void fn_80330CC4(void);
}

#endif
