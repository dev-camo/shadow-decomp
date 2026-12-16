/* Player::Npc::BossSonic::SubControlDodge (class name from RTTI): the task through which Boss
 * Sonic's controls make him dodge sideways. The file name is a placeholder after the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/BossSonic.h"
#include "Game/BossSonicControlRestart.h"
#include "Game/CharInfo.h"
#include "Game/Npc.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerControlCommands.h"
#include "Game/PlayerController.h"
#include "Game/Task.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Player {
namespace Npc {
namespace BossSonic {

/* Starts the dodge when both of the work's characters are live (behaviour from the commands it
 * sends; name a placeholder): sets bit 0x3C of the character's field_0xA8 set, stores the
 * direction in its field_0x18 and sends it an AccelerateInputCommand with that direction and a
 * StartJumpCommand. The direction is the horizontal cross product of the vector from the character
 * to the character at field_0x20 with the y axis, normalised, and negated when its dot product
 * with that vector is 0 or more; that product is 0 apart from rounding, so which case occurs
 * depends on rounding. The vector to the target (m_target) is computed and normalised but not used
 * (USA (GUPE8P) 0x80339EA4-0x80339EC4). Unchecked contract: work is never null, and its character
 * (m_npc) is live whenever both weak pointers are. */
static void fn_80339DF0(const boost::shared_ptr<BossSonicWork> &work) {
    if (!work->m_target.expired() && !work->field_0x20.expired()) {
        boost::shared_ptr<Npc> npc = work->m_npc.lock();
        boost::shared_ptr<CharInfo> target = work->m_target.lock();
        boost::shared_ptr<CharInfo> partner = work->field_0x20.lock();
        Fn8040Vector3 toTarget(target->m_position - npc->m_position);
        fn_8040CE74(&toTarget);
        Fn8040Vector3 toPartner(partner->m_position - npc->m_position);
        Fn8040Vector3 direction(fn_8040CFB8(toPartner, Fn8040Vector3(0.0f, 1.0f, 0.0f)));
        fn_8040CE74(&direction);
        if (fn_8040CF90(toPartner, direction) >= 0.0f) {
            fn_8040CE38(&direction, -1.0f);
        }
        npc->field_0x18 = direction;
        npc->field_0xA8.Set(0x3C);
        npc->fn_801DC980(new AccelerateInputCommand(direction, 4));
        npc->fn_801DC980(new StartJumpCommand(4));
    }
}

/* Clears bit 0x3C of the character's field_0xA8 set, which fn_80339DF0 sets (name a
 * placeholder). The character must be live. */
static void fn_80339D8C(const boost::shared_ptr<BossSonicWork> &work) {
    boost::shared_ptr<Npc> npc = work->m_npc.lock();
    npc->field_0xA8.Reset(0x3C);
}

/* Makes the character dodge (fn_80339DF0) and finishes once fn_800B7AD0 (bit 2 of its field_0xA8
 * set) is true again after two updates. While it runs, the work's field_0x4.field_0x0 is set and
 * *m_slot, which its creator passes, holds the task if it was free. Member names are inferred; the
 * slot type and the factory's void result are inferred from the one caller (USA (GUPE8P)
 * 0x80294FE0), which passes its own field at 0x2C (SubControlJump's slot is its field at 0x28) and
 * ignores the result. When fn_800B7AD0 is false at the start, the constructor finishes the task at
 * once (0x80339D28-0x80339D44) without setting the work's flag or m_frames and without dodging;
 * the destructor still clears the flag and bit 0x3C. Unchecked contract: m_work is never null, and
 * its character (m_npc) must be live wherever it is dereferenced: in the constructor (its
 * controller at 0x224, 0x80339C7C), in the destructor (fn_80339D8C's Reset, 0x80339DD0) and in
 * fn_80339DF0. Update reads m_frames, which the early-finish path leaves unset, so Update must not
 * run on a task that finished in its constructor. m_slot may be null; when it is not, it must
 * outlive the task. */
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
    : Task(work->m_npc.lock()->field_0x224), m_slot(slot), m_work(work) {
    boost::shared_ptr<Npc> npc = m_work->m_npc.lock();
    m_name = "SubControlDodge";
    if (m_slot != NULL && *m_slot == NULL) {
        *m_slot = this;
    }
    if (!fn_800B7AD0(npc)) {
        m_flags |= 1;
        return;
    }
    m_work->field_0x4.SetField0x0(true);
    fn_80339DF0(m_work);
    m_frames = 0;
}

SubControlDodge::~SubControlDodge() {
    fn_80339D8C(m_work);
    m_work->field_0x4.SetField0x0(false);
    if (m_slot != NULL && *m_slot == this) {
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
        if (fn_800B7AD0(npc)) {
            m_flags |= 1;
        }
        break;
    }
}

} // namespace BossSonic
} // namespace Npc
} // namespace Player

void fn_80339A6C(Player::Npc::BossSonic::SubControlDodge **slot,
                 const boost::shared_ptr<Player::Npc::BossSonic::BossSonicWork> &work) {
    new Player::Npc::BossSonic::SubControlDodge(slot, work);
}
