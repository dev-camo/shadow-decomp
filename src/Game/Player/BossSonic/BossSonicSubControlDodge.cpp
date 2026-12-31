/* Player::Npc::BossSonic::SubControlDodge (class name from RTTI): the task through which Boss
 * Sonic's controls make him dodge sideways. The file name is a placeholder after the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Player/BossSonic/BossSonic.h"
#include "Game/Player/BossSonic/BossSonicControlRestart.h"
#include "Game/Common/CharInfo.h"
#include "Game/Player/Npc/Npc.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerController.h"
#include "Game/Player/PlayerUtility.h"
#include "Game/System/Task.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Player {
namespace Npc {
namespace BossSonic {

/* Starts the dodge when both of the work's characters are live (name and behaviour inferred from
 * the commands it sends): sets the character's status bit ParallelMove, stores the direction in its
 * m_velocity and sends it an AccelerateInputCommand with that direction and a StartJumpCommand. The
 * direction is the horizontal cross product of the vector from the character to m_partner with the
 * y axis, normalised, and negated when its dot product with that vector is 0 or more; that product
 * is 0 apart from rounding, so which case occurs depends on rounding. The vector to the target
 * (m_target) is computed and normalised but not used (USA (GUPE8P) 0x80339EA4-0x80339EC4).
 * Unchecked contract: work is never null, and its character (m_npc) is live whenever both weak
 * pointers are. */
static void StartDodge(const boost::shared_ptr<BossSonicWork> &work) {
    if (!work->m_target.expired() && !work->m_partner.expired()) {
        boost::shared_ptr<Npc> npc = work->m_npc.lock();
        boost::shared_ptr<CharInfo> target = work->m_target.lock();
        boost::shared_ptr<CharInfo> partner = work->m_partner.lock();
        Vector3 toTarget(target->m_position - npc->m_position);
        toTarget.Normalize();
        Vector3 toPartner(partner->m_position - npc->m_position);
        Vector3 direction(Cross(toPartner, Vector3(0.0f, 1.0f, 0.0f)));
        direction.Normalize();
        if (Dot(toPartner, direction) >= 0.0f) {
            direction *= -1.0f;
        }
        npc->m_velocity = direction;
        npc->m_status.Set(PlayerStatus::ParallelMove);
        npc->ReceiveCommand(new AccelerateInputCommand(direction, 4));
        npc->ReceiveCommand(new StartJumpCommand(4));
    }
}

/* Clears the character's status bit ParallelMove, which StartDodge sets (name inferred). The
 * character must be live. */
static void EndDodge(const boost::shared_ptr<BossSonicWork> &work) {
    boost::shared_ptr<Npc> npc = work->m_npc.lock();
    npc->m_status.Reset(PlayerStatus::ParallelMove);
}

/* Makes the character dodge (StartDodge) and finishes once it stands on the ground again
 * (IsPlayerOnGround), from the third update on. While it runs, m_work->m_state.m_locked is set and
 * *m_slot, which its creator passes, holds the task if it was free. Member names are inferred; the
 * slot type and the factory's void result are inferred from ControlAI, which passes its own m_dodge
 * slot and ignores the result. When the character is not on the ground at the start, the
 * constructor finishes the task at once without setting m_locked or m_frames and without dodging;
 * the destructor still clears m_locked and ParallelMove. Unchecked contract: m_work is never null,
 * and its character (m_npc) must be live wherever it is dereferenced: in the constructor (its
 * controller), in the destructor (EndDodge's Reset) and in StartDodge. Update reads m_frames, which
 * the early-finish path leaves unset, so Update must not run on a task that finished in its
 * constructor. m_slot may be null; when it is not, it must outlive the task. */
class SubControlDodge : public Task {
  public:
    SubControlDodge(SubControlDodge **slot, const boost::shared_ptr<BossSonicWork> &work);
    virtual ~SubControlDodge();
    virtual void Update(float dt);

  private:
    /* 0x28 */ SubControlDodge **m_slot;
    /* 0x2C */ boost::shared_ptr<BossSonicWork> m_work;
    /* Counts the first two updates, during which the dodge only waits. */
    /* 0x34 */ int m_frames;
};
CHECK_SIZEOF(SubControlDodge, 0x38);

SubControlDodge::SubControlDodge(SubControlDodge **slot,
                                 const boost::shared_ptr<BossSonicWork> &work)
    : Task(work->m_npc.lock()->m_controller), m_slot(slot), m_work(work) {
    boost::shared_ptr<Npc> npc = m_work->m_npc.lock();
    m_name = "SubControlDodge";
    if (m_slot && !*m_slot) {
        *m_slot = this;
    }
    if (!IsPlayerOnGround(npc)) {
        Finish();
        return;
    }
    m_work->m_state.SetLocked(true);
    StartDodge(m_work);
    m_frames = 0;
}

SubControlDodge::~SubControlDodge() {
    EndDodge(m_work);
    m_work->m_state.SetLocked(false);
    if (m_slot && *m_slot == this) {
        *m_slot = NULL;
    }
}

void SubControlDodge::Update(float dt) {
    boost::shared_ptr<Npc> npc = m_work->m_npc.lock();
    switch (m_frames) {
    case 0:
    case 1:
        m_frames++;
        break;
    default:
        if (IsPlayerOnGround(npc)) {
            Finish();
        }
        break;
    }
}

void CreateSubControlDodge(SubControlDodge **slot, const boost::shared_ptr<BossSonicWork> &work) {
    new SubControlDodge(slot, work);
}

} // namespace BossSonic
} // namespace Npc
} // namespace Player
