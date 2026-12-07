#ifndef GAME_STAGESEQUENCEMANAGER_H
#define GAME_STAGESEQUENCEMANAGER_H

#include "Game/GameSystem.h"
#include "Game/StageSequenceBase.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace StageSequence {

/* StageSequence::Manager (class name from RTTI, base GameSystem): 0x10-byte GameSystem that
 * UnkObject_801E59B8::fn_801E5860 and fn_801E590C create for kind 5. Tracks the active sequence
 * mode in field_0x4 (initialized to -1) and owns the active StageSequenceBase phase in m_phase. */
class Manager : public GameSystem {
  public:
    Manager();
    virtual ~Manager();
    /* Dispatches on s_nextMode and always returns true. For s_nextMode == -1, clears m_phase only
     * and leaves field_0x4 and s_currentMode unchanged. For s_nextMode in 0..7, clears m_phase,
     * records field_0x4 / s_currentMode / lbl_8057D6A0.field_0xCC, and replaces m_phase with a
     * newly allocated StageSequence::*::Phase; if that allocation fails, m_phase remains empty
     * even though the mode was recorded and this slot returns true, causing UnkSlot2 to return 1
     * and end this GameSystem on the frame-loop path. Any other s_nextMode value leaves m_phase
     * and the recorded modes unchanged. */
    virtual bool UnkSlot1();
    /* Returns 0 when m_phase is non-null and m_phase->UnkSlot1() returns true; otherwise returns
     * 1. */
    virtual int UnkSlot2();
    /* Resets s_nextMode to -1, requests GameSystem kind 4 (Advertise) via
     * Singleton<UnkObject_801E59B8>::Instance()->fn_801E5840(), and returns true. */
    virtual bool UnkSlot3();
    /* Calls m_phase->UnkSlot2() when m_phase is non-null. */
    virtual void UnkSlot4();

    /* Sets s_nextMode (USA 0x802CF1DC; name inferred). */
    static void SetNextMode(s32 mode);
    /* Returns s_currentMode (USA 0x802CF1D4; name inferred). */
    static s32 GetCurrentMode();

    static s32 s_nextMode;    /* name inferred; initialized to -1 */
    static s32 s_currentMode; /* name inferred; initialized to -1 */

    /* 0x4 */ s32 field_0x4;
    /* 0x8 */ boost::shared_ptr<StageSequenceBase> m_phase; /* name inferred */
};
CHECK_SIZEOF(StageSequence::Manager, 0x10);

} // namespace StageSequence

#endif
