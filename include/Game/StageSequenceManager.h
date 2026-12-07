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
    /* Resets m_phase and, for s_nextMode in 0..7, records field_0x4 / s_currentMode /
     * lbl_8057D6A0.field_0xCC and creates the corresponding StageSequence::*::Phase in m_phase;
     * for s_nextMode == -1 resets m_phase only. Always returns true. */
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
