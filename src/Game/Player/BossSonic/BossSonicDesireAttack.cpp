/* Player::Npc::BossSonic::Desire::Attack (class name from RTTI). The file name is inferred from
 * the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Player/BossSonic/BossSonicDesireBase.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Player/BossSonic/BossSonicControlRestart.h"
#include "Game/Common/CharInfo.h"
#include "Game/Boss/Diablon/Diablon.h"
#include "Game/Player/Npc/Npc.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerUtility.h"
#include "Game/Math/Geometry.h"
#include <cmath>

namespace Player {
namespace Npc {
namespace BossSonic {
namespace Desire {

/* Fills while CanAttack holds (behaviour from Update; method names inferred). Unchecked contract:
 * m_work and m_work->m_params are never null. The work's character (m_npc) may have expired:
 * IsPlayerOnGround is false for a null pointer, so CanAttack returns before using it. */
class Attack : public BossSonicDesireBase {
  public:
    explicit Attack(const boost::shared_ptr<BossSonicWork> &work);
    virtual ~Attack();
    virtual void Update(float dt);
    virtual void OnSelect();

    /* Returns whether the target can be attacked (name inferred): it has not expired, Boss Sonic
     * stands on the ground (IsPlayerOnGround), the target lies within
     * m_params->sonicAttackConeHalfAngleDeg degrees of the direction Boss Sonic faces
     * (PlayerBase::GetForward) and no further away than m_params->sonicAttackMaxDist. */
    bool CanAttack();
};
CHECK_SIZEOF(Attack, 0x1C);

Attack::Attack(const boost::shared_ptr<BossSonicWork> &work)
    : BossSonicDesireBase(work, "Attack", 1) {}

Attack::~Attack() {}

/* While CanAttack holds, adds dt divided by m_params->sonicAttackDesireFillTime, or 1 when that
 * time is 0 or less. */
void Attack::Update(float dt) {
    if (CanAttack()) {
        float fillTime = m_work->m_params->sonicAttackDesireFillTime;
        m_value += fillTime <= 0.0f ? 1.0f : dt / fillTime;
    }
}

/* Requests ACTION_ATTACK in m_work->m_state, then empties the desire. */
void Attack::OnSelect() {
    BossSonicDesireBase::OnSelect();
    m_work->m_state.Request(WorkState::ACTION_ATTACK);
    m_value = 0.0f;
}

bool Attack::CanAttack() {
    if (m_work->m_target.expired()) {
        return false;
    }
    boost::shared_ptr<Npc> npc = m_work->m_npc.lock();
    boost::shared_ptr<CharInfo> target = m_work->m_target.lock();
    if (!IsPlayerOnGround(npc)) {
        return false;
    }
    Vector3 forward(npc->GetForward());
    Vector3 offset(target->m_position - npc->m_position);
    float dot = Dot(forward, offset.Normalized());
    if (dot < std::cos(DegreesToRadians(m_work->m_params->sonicAttackConeHalfAngleDeg))) {
        return false;
    }
    float dist = offset.Length();
    if (dist > m_work->m_params->sonicAttackMaxDist) {
        return false;
    }
    return true;
}

boost::shared_ptr<BossSonicDesireBase> CreateAttack(const boost::shared_ptr<BossSonicWork> &work) {
    return boost::shared_ptr<BossSonicDesireBase>(new Attack(work));
}

} // namespace Desire
} // namespace BossSonic
} // namespace Npc
} // namespace Player
