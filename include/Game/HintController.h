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
    /* A negative value takes the type of the selected mission (MissionManager::m_selected). */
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
 * UnkManager_80109D64::EntryMessage and returns to state 0. When the branch is negative it passes
 * the type of the selected mission as the branch (MissionManager::m_selected, 0-2; for any other
 * value it makes no request but still returns to state 0). State 2 finishes the gadget
 * (Gadget::Deactivate and Finish). Member names and the names of the non-virtual methods are
 * inferred. */
class HintController : public Gadget {
  public:
    HintController(Task *parent, SetAdapter *owner);
    virtual ~HintController();
    virtual void UpdateBody(float dt);
    /* Empty. */
    virtual void UpdateDebug(float dt);
    /* Empty. */
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Loads stg<stage>/stg<stage>_hint.bin and builds its entry table (name inferred). */
    static void Initialize();
    /* Deletes the hint table, frees the loaded file and clears the entries (name inferred). */
    static void Finalize();
    /* Creates the gadget under the Gadget root. */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position and rotation into the character info, then sets the state,
     * the timer, the entry and the entry index to 0 (name inferred). */
    void ReadOwner(SetAdapter *owner);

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
