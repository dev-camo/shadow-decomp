#ifndef GAME_HINTCONTROLLER_H
#define GAME_HINTCONTROLLER_H

#include "Game/Gadget.h"
#include "Game/GadgetCharInfo.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* A 0xC-byte entry of the stage's hint file (placeholder name): the descriptor's first hook loads
 * stg<stage>/stg<stage>_hint.bin and keeps the first array of the file's table, and
 * HintController steps through its entries until one whose message id is -1. */
struct UnkHintEntry_802F2F5C {
    /* 0x0 */ s32 messageId;
    /* A negative value takes the branch from the word at 0x20 of UnkManager_8006D6A8. */
    /* 0x4 */ s32 branch;
    /* The time HintController waits before requesting the message, in the units of dt. */
    /* 0x8 */ float delay;
};
CHECK_SIZEOF(UnkHintEntry_802F2F5C, 0xC);

namespace HintController {

/* HintController::HintController (class name from RTTI, with Task and Gadget as its bases; the
 * gadget's descriptor is "HINT CONTROLLER"): requests the messages of the stage's hint file in
 * turn. In state 0 it takes the next entry: one with message id -1 moves it to state 2, any other
 * starts the entry's delay in state 1. In state 1 it counts the delay down by dt; when the
 * remaining time is 0 or less (not when it is NaN) it requests the entry's message through
 * fn_801FAF00 and returns to state 0. When the branch is negative it passes the branch 0, 1 or 2
 * equal to the word at 0x20 of UnkManager_8006D6A8; for any other value of that word it makes no
 * request but still returns to state 0. State 2 finishes the gadget (fn_8015A794 and Task flag
 * 0x01). Member names and the names of the non-virtual methods are inferred. */
class HintController : public Gadget {
  public:
    HintController(Task *parent, UnkGadgetOwner_800C9CD0 *owner);
    virtual ~HintController();
    virtual void UpdateBody(float dt);
    /* Empty. */
    virtual void fn_800CBC1C(float dt);
    /* Empty. */
    virtual void ResetFromOwner(UnkGadgetOwner_800C9CD0 *owner);

    /* Creates the gadget under task layer 11. */
    static void Create(UnkGadgetOwner_800C9CD0 *owner);

    /* Copies the owner's position and rotation into the character info, then sets the state,
     * the timer, the entry and the entry index to 0 (name inferred). */
    void ReadOwner(UnkGadgetOwner_800C9CD0 *owner);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ int m_state;
    /* The index of the next entry. */
    /* 0x3C */ int m_index;
    /* 0x40 */ const UnkHintEntry_802F2F5C *m_entry;
    /* The remaining delay of m_entry. */
    /* 0x44 */ float m_timer;
};
CHECK_SIZEOF(HintController, 0x48);

} // namespace HintController

#endif
