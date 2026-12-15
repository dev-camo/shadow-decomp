#ifndef GAME_BOSSSONICCONTROLRESTART_H
#define GAME_BOSSSONICCONTROLRESTART_H

#include "Game/PlayerControl.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkDesireManager_80337510.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;

namespace Boss {
namespace Diablon {
/* Diablon's parameter table (Game/Diablon.h). BossSonicWork's constructor picks one of the same
 * three tables as DiablonSet::CreateDiablon. */
struct UnkDiablonParams_80558710;
} // namespace Diablon
} // namespace Boss

namespace Player {
namespace Npc {

class Npc;

namespace BossSonic {

/* The 1-byte object that BossSonicWork's constructor creates (placeholder name after its
 * constructor at USA 0x8033A8B4; layout not recovered here). */
struct UnkObject_8033A8B4;

/* Player::Npc::BossSonic::BossSonicWork (class name from boost::checked_deleter RTTI): shared
 * state held by Boss Sonic's controls, created by BossSonic (Game/BossSonic.cpp). Member types
 * follow the constructor at USA 0x8033A790; the bytes at 0x30 are not touched there. */
struct BossSonicWork {
    /* Stores npc at 0x10 (BossSonic passes itself) and a new object at 0x3C, null when the
     * allocation fails; the destructor deletes it (USA 0x8033A6B8). At 0x2C it stores a table
     * chosen by the first word of lbl_8057D6A0's record at 0xA8: 0x80558710 for 0x263,
     * 0x805587F4 for 0x265, 0x805588D8 otherwise. */
    explicit BossSonicWork(const boost::weak_ptr<Npc> &npc);
    ~BossSonicWork();

    /* Stores value in field_0x4 (name inferred).
     * Matching workaround: SubControlJump's Start and End (USA 0x8033770C and 0x803376B8) call
     * shared_ptr<BossSonicWork>::operator-> out of line (USA 0x80294AD0) where they store 1 and 0
     * there. Going through this one-statement inline keeps that call; a direct store
     * m_work->field_0x4 inlines the operator. fn_802949EC and fn_80294E40 (still assembly, after
     * Game/BossSonic.cpp) store 1 to field_0x8 through the same out-of-line call (stores at USA
     * 0x80294A7C, 0x80294FAC, 0x80294FD8 and 0x80294FF8). Revisit if another BossSonicWork user
     * shows the real accessor. */
    void SetField0x4(bool value) {
        field_0x4 = value;
    }

    /* 0x00 */ UnkBitFlagWord<u32> field_0x0;
    /* 0x04 */ u8 field_0x4;
    /* Set to 1 by the constructor. */
    /* 0x08 */ s32 field_0x8;
    /* 0x0C */ s32 field_0xC;
    /* 0x10 */ boost::weak_ptr<Npc> m_npc;
    /* 0x18 */ boost::weak_ptr<CharInfo> m_target;
    /* The character that BossSonic's creator receives (Game/DiablonSetData.cpp passes its
     * Diablon). */
    /* 0x20 */ boost::weak_ptr<CharInfo> field_0x20;
    /* 0x28 */ UnkDesireManager_80337510 field_0x28;
    /* 0x2C */ const Boss::Diablon::UnkDiablonParams_80558710 *field_0x2C;
    /* 0x30 */ u8 field_0x30[0xC];
    /* 0x3C */ boost::scoped_ptr<UnkObject_8033A8B4> field_0x3C;
};
CHECK_OFFSETOF(BossSonicWork, m_npc, 0x10);
CHECK_OFFSETOF(BossSonicWork, m_target, 0x18);
CHECK_OFFSETOF(BossSonicWork, field_0x20, 0x20);
CHECK_OFFSETOF(BossSonicWork, field_0x28, 0x28);
CHECK_OFFSETOF(BossSonicWork, field_0x3C, 0x3C);
CHECK_SIZEOF(BossSonicWork, 0x40);

} // namespace BossSonic
} // namespace Npc
} // namespace Player

extern "C" {
/* Allocates the Boss Sonic restart control (an unnamed-namespace subclass of
 * Player::Control::ControlBase, 0x1C bytes, id 4, name "BossSonicRestart") bound to work.
 * Returns null if operator new fails. work must be non-null; its m_npc weak pointer is locked
 * without a null check in the constructor (and in fn_8009E1A4 and Update), so the NPC and its
 * state (0x290) and controller (0x224) must be live when those methods run.
 *
 * Behaviour and signature inferred from the body (USA (GUPE8P) 0x8033D79C) and its caller at
 * 0x802954B8. */
Player::Control::ControlBase *
fn_8033D79C(const boost::shared_ptr<Player::Npc::BossSonic::BossSonicWork> &work);
}

#endif
