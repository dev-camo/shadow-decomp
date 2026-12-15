/* Player::Npc::BossSonic::Desire::CounterAttack (class name from RTTI). The file name is inferred
 * from the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/BossSonicDesireBase.h"
#include "Game/BossSonicControlRestart.h"
#include "Game/Diablon.h"

namespace Player {
namespace Npc {
namespace BossSonic {
namespace Desire {

/* Fills while bit 1 of the work's field_0x0 is set (behaviour from Update; method names are
 * inferred). Unchecked contract: m_work and its parameter table (field_0x2C) are never null. */
class CounterAttack : public BossSonicDesireBase {
  public:
    explicit CounterAttack(const boost::shared_ptr<BossSonicWork> &work)
        : BossSonicDesireBase(work, "CounterAttack", 2) {}
    virtual ~CounterAttack();
    virtual void Update(float dt);
    virtual void OnSelect();
};
CHECK_SIZEOF(CounterAttack, 0x1C);

CounterAttack::~CounterAttack() {}

/* While bit 1 of the work's field_0x0 is set, adds dt divided by the table's field_0xD4, or 1 when
 * that time is 0 or less. */
void CounterAttack::Update(float dt) {
    if (m_work->TestFlag(1)) {
        float fillTime = m_work->field_0x2C->field_0xD4;
        m_value += fillTime <= 0.0f ? 1.0f : dt / fillTime;
    }
}

/* Consumes bit 1 of the work's field_0x0: when it is set, resets it and passes 4 to the state at
 * field_0x4. Then empties the desire. */
void CounterAttack::OnSelect() {
    BossSonicDesireBase::OnSelect();
    if (m_work->TestFlag(1)) {
        m_work->ResetFlag(1);
        m_work->field_0x4.fn_8033A8DC(4);
    }
    m_value = 0.0f;
}

} // namespace Desire
} // namespace BossSonic
} // namespace Npc
} // namespace Player

boost::shared_ptr<Player::Npc::BossSonic::Desire::BossSonicDesireBase>
fn_80337BF8(const boost::shared_ptr<Player::Npc::BossSonic::BossSonicWork> &work) {
    return boost::shared_ptr<Player::Npc::BossSonic::Desire::BossSonicDesireBase>(
        new Player::Npc::BossSonic::Desire::CounterAttack(work));
}
