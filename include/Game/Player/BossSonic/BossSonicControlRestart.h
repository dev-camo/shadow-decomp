#ifndef GAME_PLAYER_BOSSSONIC_BOSSSONICCONTROLRESTART_H
#define GAME_PLAYER_BOSSSONIC_BOSSSONICCONTROLRESTART_H

#include "Game/Player/PlayerControl.h"
#include "Game/System/BitSet.h"
#include "Game/Boss/BossDesireManager.h"
#include "Game/Math/Geometry.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;

namespace Boss {
namespace Diablon {
/* Diablon's parameter table (Diablon.h). BossSonicWork's constructor picks one of the same
 * three tables as DiablonSet::CreateDiablon. */
struct DiablonParams;
} // namespace Diablon
} // namespace Boss

namespace Player {
namespace Npc {

class Npc;

namespace BossSonic {

/* The 1-byte object that BossSonicWork's constructor creates (placeholder name after its
 * constructor at USA 0x8033A8B4; defined in BossSonicWork.cpp). */
struct UnkObject_8033A8B4;

/* The 0xC-byte action state at 0x4 of BossSonicWork (struct, enum, method and member names
 * inferred). BossSonicWork's constructor clears m_locked and m_next and sets m_current to
 * ACTION_IDLE. On the PS2 release (SLUS-21261, 0x644630-0x644658), m_current and m_next are
 * stored as one byte each at offsets 1 and 2, confirming they are enum types. */
struct WorkState {
    enum Action {
        ACTION_NONE = 0,
        ACTION_IDLE = 1,
        ACTION_MOVE = 2,
        ACTION_ATTACK = 3,
        ACTION_COUNTER_ATTACK = 4,
        ACTION_DODGE = 5
    };

    /* Inlined into BossSonicWork's constructor (USA 0x8033A7B4 to 0x8033A7C4). */
    WorkState() : m_locked(false), m_current(ACTION_IDLE), m_next(ACTION_NONE) {}

    /* Stores value in m_locked (name inferred). Matching workaround: SubControlJump's Start and
     * End (USA 0x8033770C and 0x803376B8) and SubControlDodge's constructor and destructor
     * (0x80339D4C and 0x80339BE0) call shared_ptr<BossSonicWork>::operator-> out of line (USA
     * 0x80294AD0) where they store 1 and 0 here. Going through this one-statement inline keeps
     * that call; a direct store m_work->m_state.m_locked inlines the operator. The AI control
     * (BossSonicControlAI.cpp) stores to m_current through the same out-of-line call with
     * SetCurrent (stores at USA 0x80294A7C, 0x80294FAC, 0x80294FD8 and 0x80294FF8). Revisit if
     * another BossSonicWork user shows the real accessor. */
    void SetLocked(bool value) {
        m_locked = value;
    }
    /* Read and write m_current, the action that Boss Sonic's AI control dispatches on (names
     * inferred). Matching workaround: like SetLocked, these keep the out-of-line
     * shared_ptr<BossSonicWork>::operator-> call that the AI control's Update makes before each
     * access (USA (GUPE8P) 0x80294EDC, 0x80294FA4, 0x80294FD0 and 0x80294FF0) and that its
     * goal-point step MoveToGoal makes (0x80294A74). Revisit with SetLocked. */
    Action GetCurrent() const {
        return m_current;
    }
    void SetCurrent(Action value) {
        m_current = value;
    }
    /* Stores action in m_next unless m_locked is set (name and behaviour inferred from body;
     * USA 0x8033A8DC). The CounterAttack desire's OnSelect passes ACTION_COUNTER_ATTACK when bit
     * 1 of m_flags is set, after resetting that bit; Move, Attack and Dodge pass ACTION_MOVE,
     * ACTION_ATTACK and ACTION_DODGE. */
    void Request(Action action);
    /* Returns whether m_next is not ACTION_NONE (name and behaviour inferred from body; USA
     * 0x8033A8CC). */
    bool HasPending() const;
    /* Copies m_next to m_current and clears m_next to ACTION_NONE (name and behaviour inferred
     * from body; USA 0x8033A8B8). ControlAI::Update calls it when HasPending returns true. */
    void ApplyPending();

    /* Set by SubControlJump and SubControlDodge while their tasks run. */
    /* 0x0 */ bool m_locked;
    /* Compared with ACTION_IDLE by the Move desire's Update, which fills only then. */
    /* 0x4 */ Action m_current;
    /* 0x8 */ Action m_next;
};
CHECK_SIZEOF_GC(WorkState, 0xC);

/* Player::Npc::BossSonic::BossSonicWork (class name from boost::checked_deleter RTTI): shared
 * state held by Boss Sonic's controls, created by BossSonic (BossSonic.cpp). Member types
 * follow the constructor at USA 0x8033A790; the bytes at 0x30 are not touched there. */
struct BossSonicWork {
    /* Stores npc at 0x10 (BossSonic passes itself) and a new object at 0x3C, null when the
     * allocation fails; the destructor deletes it (USA 0x8033A6B8). At 0x2C it stores a table
     * chosen by g_gameState.currentStage.stageNumber: g_diablonStage611Params for 611,
     * g_diablonStage613Params for 613, g_diablonDefaultParams otherwise. */
    explicit BossSonicWork(const boost::weak_ptr<Npc> &npc);
    ~BossSonicWork();

    /* Sets m_target to the listed character nearest to Boss Sonic (name and behaviour inferred from
     * body; USA 0x8033A5D4). Defined in BossSonicWork.cpp with the constructor and destructor.
     * ControlAI::Update calls it unless play is stopped, then tests whether m_target has expired.
     * dt is not read; the North American Xbox release passes it all the same (0xBEDA0). */
    void UpdateTarget(float dt);

    /* Bit indices of m_flags (names inferred from BossSonicExecuter::OnCommand and desires). */
    enum Flag {
        FLAG_TO_UNDER = 0,       /* ToUnderCommand */
        FLAG_COUNTER_ATTACK = 1, /* AnnounceAttackCommand::KIND_HOMING_ATTACK */
        FLAG_DODGE = 2           /* AnnounceAttackCommand::KIND_GUN */
    };

    /* Test, set and reset a bit of m_flags (names inferred).
     * Matching workaround: CounterAttack and Dodge call shared_ptr<BossSonicWork>::operator->
     * out of line before testing or resetting a bit. Their OnSelect and Update functions start
     * at USA (GUPE8P) 0x80337DC8 and 0x80337E34, and 0x803381B0 and 0x8033821C respectively.
     * Move calls the same operator at 0x80338B1C before TestFlag(FLAG_TO_UNDER). BossSonicExecuter
     * calls it at 0x803390B4, 0x80339224 and 0x80339238 before setting bits. These accessors
     * preserve the calls. Direct operations on m_work->m_flags inline the operator. Revisit if
     * another BossSonicWork user reveals the original flag accessors. */
    bool TestFlag(Flag bit) const {
        return m_flags.Test(bit);
    }
    void SetFlag(Flag bit) {
        m_flags.Set(bit);
    }
    void ResetFlag(Flag bit) {
        m_flags.Reset(bit);
    }

    /* 0x00 */ BitSet32 m_flags;
    /* 0x04 */ WorkState m_state;
    /* 0x10 */ boost::weak_ptr<Npc> m_npc;
    /* 0x18 */ boost::weak_ptr<CharInfo> m_target;
    /* The partner character passed to BossSonic::Create (DiablonSetData.cpp passes its
     * Diablon; name inferred). */
    /* 0x20 */ boost::weak_ptr<CharInfo> m_partner;
    /* 0x28 */ Boss::Desire::DesireManager m_desires;
    /* 0x2C */ const Boss::Diablon::DiablonParams *m_params;
    /* Movement goal chosen by Move (name and role inferred). In ACTION_MOVE, MoveToGoal
     * subtracts the character's position from this point and uses the horizontal direction for
     * AccelerateInputCommand. */
    /* 0x30 */ Vector3 m_moveGoal;
    /* 0x3C */ boost::scoped_ptr<UnkObject_8033A8B4> field_0x3C;
};
CHECK_OFFSETOF_GC(BossSonicWork, m_npc, 0x10);
CHECK_OFFSETOF_GC(BossSonicWork, m_target, 0x18);
CHECK_OFFSETOF_GC(BossSonicWork, m_partner, 0x20);
CHECK_OFFSETOF_GC(BossSonicWork, m_desires, 0x28);
CHECK_OFFSETOF_GC(BossSonicWork, field_0x3C, 0x3C);
CHECK_SIZEOF_GC(BossSonicWork, 0x40);
CHECK_SIZEOF_PS2(BossSonicWork, 0x50);

/* Allocates the Boss Sonic restart control (an unnamed-namespace subclass of
 * Player::Control::ControlBase, 0x1C bytes, name "BossSonicRestart") bound to work. Returns null if
 * operator new fails. work must be non-null; its m_npc weak pointer is locked without a null check
 * in the constructor (and in Initialize and Update), so the NPC and its controller (0x224) must be
 * live when those methods run.
 *
 * Name, behaviour and signature inferred from the body (USA (GUPE8P) 0x8033D79C) and its caller in
 * SonicTypeControl. */
Control::ControlBase *CreateControlRestart(const boost::shared_ptr<BossSonicWork> &work);

} // namespace BossSonic
} // namespace Npc
} // namespace Player

#endif
