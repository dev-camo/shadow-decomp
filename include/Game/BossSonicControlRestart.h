#ifndef GAME_BOSSSONICCONTROLRESTART_H
#define GAME_BOSSSONICCONTROLRESTART_H

#include "Game/PlayerControl.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkDesireManager_80337510.h"
#include "Game/fn_8040_vector_types.h"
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
 * constructor at USA 0x8033A8B4; defined in Game/BossSonicWork.cpp). */
struct UnkObject_8033A8B4;

/* The 0xC bytes at 0x4 of BossSonicWork (placeholder name, after its method at USA (GUPE8P)
 * 0x8033A8DC; member meanings inferred). They form one object: the CounterAttack desire passes
 * the work's address plus 4 to 0x8033A8DC (USA 0x80337E10), which reads the byte at its offset 0
 * and writes the word at its offset 8. BossSonicWork's constructor clears field_0x0 and field_0x8
 * and sets field_0x4 to 1. */
struct UnkBossSonicWorkState_8033A8DC {
    /* Inlined into BossSonicWork's constructor (USA 0x8033A7B4 to 0x8033A7C4). */
    UnkBossSonicWorkState_8033A8DC() : field_0x0(0), field_0x4(1), field_0x8(0) {}

    /* Stores value in field_0x0 (name inferred). Matching workaround: SubControlJump's Start and
     * End (USA 0x8033770C and 0x803376B8) and SubControlDodge's constructor and destructor
     * (0x80339D4C and 0x80339BE0) call shared_ptr<BossSonicWork>::operator-> out of line (USA
     * 0x80294AD0) where they store 1 and 0 here. Going through this one-statement inline keeps
     * that call; a direct store m_work->field_0x4.field_0x0 inlines the operator. The AI control
     * (Game/BossSonicControlAI.cpp) stores to field_0x4 through the same out-of-line call
     * with SetField0x4 (stores at USA 0x80294A7C, 0x80294FAC, 0x80294FD8 and 0x80294FF8). Revisit
     * if another BossSonicWork user shows the real accessor. */
    void SetField0x0(bool value) {
        field_0x0 = value;
    }
    /* Read and write field_0x4, the state that Boss Sonic's AI control dispatches on (names
     * inferred). Matching workaround: like SetField0x0, these keep the out-of-line
     * shared_ptr<BossSonicWork>::operator-> call that the AI control's Update makes before each
     * access (USA (GUPE8P) 0x80294EDC, 0x80294FA4, 0x80294FD0 and 0x80294FF0) and that its
     * goal-point step fn_802949EC makes (0x80294A74). Revisit with SetField0x0. */
    s32 GetField0x4() const {
        return field_0x4;
    }
    void SetField0x4(s32 value) {
        field_0x4 = value;
    }
    /* Stores value in field_0x8 unless field_0x0 is set (USA 0x8033A8DC; behaviour from its body;
     * the void return and the s32 parameter are inferred). The CounterAttack desire's OnSelect
     * passes 4 when bit 1 of the work's field_0x0 is set, after resetting that bit; the Move,
     * Attack and Dodge desires' OnSelect pass 2, 3 and 5. */
    void fn_8033A8DC(s32 value);
    /* Returns whether field_0x8 is non-zero (USA 0x8033A8CC; behaviour from its body; the bool
     * return follows the caller's byte test at 0x80294EBC). */
    bool fn_8033A8CC();
    /* Copies field_0x8 to field_0x4 and clears field_0x8 (USA 0x8033A8B8; behaviour from its
     * body; the void return is inferred). The AI control's Update (Game/BossSonicControlAI.cpp)
     * calls it at 0x80294ECC when fn_8033A8CC returns true (0x80294EB8). */
    void fn_8033A8B8();

    /* Set by SubControlJump and SubControlDodge while their tasks run. */
    /* 0x0 */ u8 field_0x0;
    /* Compared with 1 by the Move desire's Update (USA 0x80338BC4), which fills only then. */
    /* 0x4 */ s32 field_0x4;
    /* 0x8 */ s32 field_0x8;
};
CHECK_SIZEOF(UnkBossSonicWorkState_8033A8DC, 0xC);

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

    /* Sets m_target to the listed character nearest to Boss Sonic (USA 0x8033A5D4; behaviour from
     * its body; the void return is inferred). Defined in Game/BossSonicWork.cpp with the
     * constructor and destructor. The AI control's Update (Game/BossSonicControlAI.cpp) calls it
     * at 0x80294E78 unless the byte at 0xC8 of lbl_8057D6A0 is set, then tests whether m_target
     * has expired. */
    void fn_8033A5D4();

    /* Test, set and reset a bit of field_0x0 (names inferred).
     * Matching workaround: CounterAttack and Dodge call shared_ptr<BossSonicWork>::operator->
     * out of line before testing or resetting a bit. Their OnSelect and Update functions start
     * at USA (GUPE8P) 0x80337DC8 and 0x80337E34, and 0x803381B0 and 0x8033821C respectively.
     * Move calls the same operator at 0x80338B1C before TestFlag(0). BossSonicExecuter calls it
     * at 0x803390B4, 0x80339224 and 0x80339238 before setting bits. These accessors preserve
     * the calls. Direct operations on m_work->field_0x0 inline the operator. Revisit if another
     * BossSonicWork user reveals the original flag accessors. */
    bool TestFlag(int bit) const {
        return field_0x0.Test(bit);
    }
    void SetFlag(int bit) {
        field_0x0.Set(bit);
    }
    void ResetFlag(int bit) {
        field_0x0.Reset(bit);
    }

    /* 0x00 */ UnkBitFlagWord<u32> field_0x0;
    /* 0x04 */ UnkBossSonicWorkState_8033A8DC field_0x4;
    /* 0x10 */ boost::weak_ptr<Npc> m_npc;
    /* 0x18 */ boost::weak_ptr<CharInfo> m_target;
    /* The character that BossSonic's creator receives (Game/DiablonSetData.cpp passes its
     * Diablon). */
    /* 0x20 */ boost::weak_ptr<CharInfo> field_0x20;
    /* 0x28 */ UnkDesireManager_80337510 field_0x28;
    /* 0x2C */ const Boss::Diablon::UnkDiablonParams_80558710 *field_0x2C;
    /* Movement goal chosen by Move (role inferred). In state 2, fn_802949EC subtracts the
     * character's position from this point (USA 0x80294A18) and uses the horizontal direction
     * for AccelerateInputCommand (0x80294A98). */
    /* 0x30 */ Fn8040Vector3 field_0x30;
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
