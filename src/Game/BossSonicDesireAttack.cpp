/* Player::Npc::BossSonic::Desire::Attack (class name from RTTI). The file name is inferred from
 * the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/BossSonicDesireBase.h"
#include "Game/AngleConversion.h"
#include "Game/BossSonicControlRestart.h"
#include "Game/CharInfo.h"
#include "Game/Diablon.h"
#include "Game/Npc.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/fn_8040_vector_types.h"
#include <cmath>

namespace Player {
namespace Npc {
namespace BossSonic {
namespace Desire {

/* Fills while fn_8033A1CC holds (behaviour from Update; the method names are placeholders, the
 * roles in their comments are inferred). Unchecked contract: m_work and its parameter table
 * (field_0x2C) are never null. The work's character (m_npc) may have expired: fn_800B7AD0 is
 * false for a null pointer, so fn_8033A1CC returns before using it. */
class Attack : public BossSonicDesireBase {
  public:
    explicit Attack(const boost::shared_ptr<BossSonicWork> &work)
        : BossSonicDesireBase(work, "Attack", 1) {}
    virtual ~Attack();
    virtual void Update(float dt);
    virtual void OnSelect();

    /* Returns whether the target can be attacked: it has not expired, fn_800B7AD0 holds for Boss
     * Sonic (bit 2 of his field_0xA8 set), the target lies within the table's field_0xE0 degrees
     * of the direction Boss Sonic faces (fn_800796DC) and no further away than its field_0xDC. */
    bool fn_8033A1CC();
};
CHECK_SIZEOF(Attack, 0x1C);

Attack::~Attack() {}

/* While fn_8033A1CC holds, adds dt divided by the table's field_0xD8, or 1 when that time is 0 or
 * less. */
void Attack::Update(float dt) {
    if (fn_8033A1CC()) {
        float fillTime = m_work->field_0x2C->field_0xD8;
        m_value += fillTime <= 0.0f ? 1.0f : dt / fillTime;
    }
}

/* Passes 3 to the state at the work's field_0x4, then empties the desire. */
void Attack::OnSelect() {
    BossSonicDesireBase::OnSelect();
    m_work->field_0x4.fn_8033A8DC(3);
    m_value = 0.0f;
}

bool Attack::fn_8033A1CC() {
    if (m_work->m_target.expired()) {
        return false;
    }
    boost::shared_ptr<Npc> npc = m_work->m_npc.lock();
    boost::shared_ptr<CharInfo> target = m_work->m_target.lock();
    if (!fn_800B7AD0(npc)) {
        return false;
    }
    Fn8040Vector3 forward(fn_800796DC(npc.get()));
    Fn8040Vector3 offset(target->m_position - npc->m_position);
    float dot = fn_8040CF90(forward, fn_8040CEE8(offset));
    if (dot < std::cos(DegreesToRadians(m_work->field_0x2C->field_0xE0))) {
        return false;
    }
    if (fn_8040CF50(offset) > m_work->field_0x2C->field_0xDC) {
        return false;
    }
    return true;
}

} // namespace Desire
} // namespace BossSonic
} // namespace Npc
} // namespace Player

boost::shared_ptr<Player::Npc::BossSonic::Desire::BossSonicDesireBase>
fn_8033A000(const boost::shared_ptr<Player::Npc::BossSonic::BossSonicWork> &work) {
    return boost::shared_ptr<Player::Npc::BossSonic::Desire::BossSonicDesireBase>(
        new Player::Npc::BossSonic::Desire::Attack(work));
}
