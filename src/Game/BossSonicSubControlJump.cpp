/* Player::Npc::BossSonic::SubControlJump (class name from RTTI): the task through which Boss
 * Sonic's controls make him jump and, with a target, home in on it. The file name is a
 * placeholder after the class. */
#include "Game/BossSonic.h"
#include "Game/BossSonicControlRestart.h"
#include "Game/Npc.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerControlCommands.h"
#include "Game/PlayerController.h"
#include "Game/Task.h"
#include "Game/Target.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

/* Definitions are in reverse address order because MWCC with -inline deferred emits functions
 * last-defined first. */

namespace Player {
namespace Npc {
namespace BossSonic {

/* Makes the character jump and, with a target, start a homing attack (behaviour from the command
 * classes it sends). While it runs, the work's field_0x4.field_0x0 is set and *m_slot, which its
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
    : Task(work->m_npc.lock()->field_0x224), m_slot(slot), m_work(work) {
    Start();
    m_frames = 0;
}

SubControlJump::SubControlJump(SubControlJump **slot, const boost::shared_ptr<BossSonicWork> &work,
                               const boost::weak_ptr<Target> &target)
    : Task(work->m_npc.lock()->field_0x224), m_slot(slot), m_work(work), m_target(target) {
    Start();
    m_frames = 0;
}

SubControlJump::~SubControlJump() {
    End();
}

/* Waits two updates, then finishes when bit 2 of the character's field_0xA8 set is set, or, while
 * the target has not expired and fn_800B7B58 returns true, sends a homing attack at the target
 * and finishes. */
void SubControlJump::Update(float dt) {
    boost::shared_ptr<Npc> npc = m_work->m_npc.lock();
    switch (m_frames) {
    case 0:
    case 1:
        m_frames++;
        break;
    default:
        if (fn_8006CD78(npc->field_0xA8.field_0x0, 2)) {
            m_flags |= 1;
            return;
        }
        if (!m_target.expired() && fn_800B7B58(npc)) {
            npc->fn_801DC980(new HomingAttackCommand(m_target, 4));
            m_flags |= 1;
            return;
        }
        break;
    }
}

/* Names the task, takes the slot when it is free and sets the work's field_0x4.field_0x0. Unless
 * flag 2 of the character's field_0xA0 is set, it then sends a jump command when flag 1 is set, or
 * finishes at once when it is clear. */
void SubControlJump::Start() {
    boost::shared_ptr<Npc> npc = m_work->m_npc.lock();
    m_name = "SubControlJump";
    if (m_slot != NULL && *m_slot == NULL) {
        *m_slot = this;
    }
    m_work->field_0x4.SetField0x0(true);
    if (!npc->field_0xA0.Test(2)) {
        if (npc->field_0xA0.Test(1)) {
            npc->fn_801DC980(new StartJumpCommand(4));
        } else {
            m_flags |= 1;
        }
    }
}

/* Clears the work's field_0x4.field_0x0 and gives up the slot if this task holds it. */
void SubControlJump::End() {
    m_work->field_0x4.SetField0x0(false);
    if (m_slot != NULL && *m_slot == this) {
        *m_slot = NULL;
    }
}

} // namespace BossSonic
} // namespace Npc
} // namespace Player

using Player::Npc::BossSonic::BossSonicWork;
using Player::Npc::BossSonic::SubControlJump;

void fn_80337670(SubControlJump **slot, const boost::shared_ptr<BossSonicWork> &work) {
    new SubControlJump(slot, work);
}

void fn_80337620(SubControlJump **slot, const boost::shared_ptr<BossSonicWork> &work,
                 const boost::weak_ptr<Target> &target) {
    new SubControlJump(slot, work, target);
}
