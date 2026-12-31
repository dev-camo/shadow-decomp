/* Player::Npc::BossSonic::SubControlJump (class name from RTTI): the task through which Boss
 * Sonic's controls make him jump and, with a target, home in on it. The file name is a
 * placeholder after the class. */
#include "Game/Player/BossSonic/BossSonic.h"
#include "Game/Player/BossSonic/BossSonicControlRestart.h"
#include "Game/Player/Npc/Npc.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerController.h"
#include "Game/Player/PlayerUtility.h"
#include "Game/System/Task.h"
#include "Game/Common/Target.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

/* Definitions are in reverse address order because MWCC with -inline deferred emits functions
 * last-defined first. */

namespace Player {
namespace Npc {
namespace BossSonic {

/* Makes the character jump and, with a target, start a homing attack (behaviour from the command
 * classes it sends). While it runs, the work's m_state.m_locked is set and *m_slot, which its
 * creator passes, holds the task if it was free. Member names are inferred. Unchecked contract:
 * m_work is never null, and its character (m_npc) must stay alive for the whole life of the task:
 * the constructors, Start and Update lock it and use it without a check. m_slot may be null; when
 * it is not, it must outlive the task. */
class SubControlJump : public Task {
  public:
    SubControlJump(SubControlJump **slot, const boost::shared_ptr<BossSonicWork> &work,
                   const boost::weak_ptr<Target> &target);
    SubControlJump(SubControlJump **slot, const boost::shared_ptr<BossSonicWork> &work);
    virtual ~SubControlJump();
    virtual void Update(float dt);

  private:
    void Start();
    void End();

    /* 0x28 */ SubControlJump **m_slot;
    /* 0x2C */ boost::shared_ptr<BossSonicWork> m_work;
    /* 0x34 */ boost::weak_ptr<Target> m_target;
    /* Counts the first two updates, during which the jump only waits. */
    /* 0x3C */ int m_frames;
};
CHECK_SIZEOF(SubControlJump, 0x40);

SubControlJump::SubControlJump(SubControlJump **slot, const boost::shared_ptr<BossSonicWork> &work)
    : Task(work->m_npc.lock()->m_controller), m_slot(slot), m_work(work) {
    Start();
    m_frames = 0;
}

SubControlJump::SubControlJump(SubControlJump **slot, const boost::shared_ptr<BossSonicWork> &work,
                               const boost::weak_ptr<Target> &target)
    : Task(work->m_npc.lock()->m_controller), m_slot(slot), m_work(work), m_target(target) {
    Start();
    m_frames = 0;
}

SubControlJump::~SubControlJump() {
    End();
}

/* Waits two updates, then finishes when the character's status bit OnGround is set, or, while the
 * target has not expired and IsPlayerFalling returns true, sends a homing attack at the target and
 * finishes. */
void SubControlJump::Update(float dt) {
    boost::shared_ptr<Npc> npc = m_work->m_npc.lock();
    switch (m_frames) {
    case 0:
    case 1:
        m_frames++;
        break;
    default:
        if (npc->m_status.Test(PlayerStatus::OnGround)) {
            Finish();
            return;
        }
        if (!m_target.expired() && IsPlayerFalling(npc)) {
            npc->ReceiveCommand(new HomingAttackCommand(m_target, 4));
            Finish();
            return;
        }
        break;
    }
}

/* Names the task, takes the slot when it is free and sets m_work->m_state.m_locked. Unless the
 * character's ability HomingAttack is set, it then sends a jump command when the ability Jump is
 * set, or finishes at once when it is clear. */
void SubControlJump::Start() {
    boost::shared_ptr<Npc> npc = m_work->m_npc.lock();
    m_name = "SubControlJump";
    if (m_slot && !*m_slot) {
        *m_slot = this;
    }
    m_work->m_state.SetLocked(true);
    if (!npc->m_abilities.Test(PlayerAbility::HomingAttack)) {
        if (npc->m_abilities.Test(PlayerAbility::Jump)) {
            npc->ReceiveCommand(new StartJumpCommand(4));
        } else {
            Finish();
        }
    }
}

/* Clears m_work->m_state.m_locked and gives up the slot if this task holds it. */
void SubControlJump::End() {
    m_work->m_state.SetLocked(false);
    if (m_slot && *m_slot == this) {
        *m_slot = NULL;
    }
}

void CreateSubControlJump(SubControlJump **slot, const boost::shared_ptr<BossSonicWork> &work) {
    new SubControlJump(slot, work);
}

void CreateSubControlJump(SubControlJump **slot, const boost::shared_ptr<BossSonicWork> &work,
                          const boost::weak_ptr<Target> &target) {
    new SubControlJump(slot, work, target);
}

} // namespace BossSonic
} // namespace Npc
} // namespace Player
