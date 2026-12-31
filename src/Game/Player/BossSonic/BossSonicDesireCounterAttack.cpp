/* Player::Npc::BossSonic::Desire::CounterAttack (class name from RTTI). The file name is inferred
 * from the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Player/BossSonic/BossSonicDesireBase.h"
#include "Game/Player/BossSonic/BossSonicControlRestart.h"
#include "Game/Boss/Diablon/Diablon.h"

namespace Player {
namespace Npc {
namespace BossSonic {
namespace Desire {

/* Fills while BossSonicWork::FLAG_COUNTER_ATTACK is set in m_work->m_flags (behaviour from Update;
 * method names are inferred). Unchecked contract: m_work and m_work->m_params are never null. */
class CounterAttack : public BossSonicDesireBase {
  public:
    explicit CounterAttack(const boost::shared_ptr<BossSonicWork> &work);
    virtual ~CounterAttack();
    virtual void Update(float dt);
    virtual void OnSelect();
};
CHECK_SIZEOF(CounterAttack, 0x1C);

CounterAttack::CounterAttack(const boost::shared_ptr<BossSonicWork> &work)
    : BossSonicDesireBase(work, "CounterAttack", 2) {}

CounterAttack::~CounterAttack() {}

/* While FLAG_COUNTER_ATTACK is set, adds dt divided by
 * m_params->sonicCounterAttackDesireFillTime, or 1 when that time is 0 or less. */
void CounterAttack::Update(float dt) {
    if (m_work->TestFlag(BossSonicWork::FLAG_COUNTER_ATTACK)) {
        float fillTime = m_work->m_params->sonicCounterAttackDesireFillTime;
        m_value += fillTime <= 0.0f ? 1.0f : dt / fillTime;
    }
}

/* Consumes FLAG_COUNTER_ATTACK: when it is set, resets it and requests ACTION_COUNTER_ATTACK in
 * m_state. Then empties the desire. */
void CounterAttack::OnSelect() {
    BossSonicDesireBase::OnSelect();
    if (m_work->TestFlag(BossSonicWork::FLAG_COUNTER_ATTACK)) {
        m_work->ResetFlag(BossSonicWork::FLAG_COUNTER_ATTACK);
        m_work->m_state.Request(WorkState::ACTION_COUNTER_ATTACK);
    }
    m_value = 0.0f;
}

boost::shared_ptr<BossSonicDesireBase>
CreateCounterAttack(const boost::shared_ptr<BossSonicWork> &work) {
    return boost::shared_ptr<BossSonicDesireBase>(new CounterAttack(work));
}

} // namespace Desire
} // namespace BossSonic
} // namespace Npc
} // namespace Player
