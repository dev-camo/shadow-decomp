/* Player::Npc::BossSonic::Desire::Dodge (class name from RTTI). The file name is inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/BossSonicDesireBase.h"
#include "Game/BossSonicControlRestart.h"

namespace Player {
namespace Npc {
namespace BossSonic {
namespace Desire {

/* Fills while bit 2 of the work's field_0x0 is set (behaviour from Update; method names are
 * inferred). Unchecked contract: m_work is never null. */
class Dodge : public BossSonicDesireBase {
  public:
    explicit Dodge(const boost::shared_ptr<BossSonicWork> &work)
        : BossSonicDesireBase(work, "Dodge", 3) {}
    virtual ~Dodge();
    virtual void Update(float dt);
    virtual void OnSelect();
};
CHECK_SIZEOF(Dodge, 0x1C);

Dodge::~Dodge() {}

/* While bit 2 of the work's field_0x0 is set, adds 1 per update (dt is not used), so the desire is
 * full after one update. */
void Dodge::Update(float dt) {
    if (m_work->TestFlag(2)) {
        m_value += 1.0f;
    }
}

/* Consumes bit 2 of the work's field_0x0: when it is set, resets it and passes 5 to the state at
 * field_0x4. Then empties the desire. */
void Dodge::OnSelect() {
    BossSonicDesireBase::OnSelect();
    if (m_work->TestFlag(2)) {
        m_work->ResetFlag(2);
        m_work->field_0x4.fn_8033A8DC(5);
    }
    m_value = 0.0f;
}

} // namespace Desire
} // namespace BossSonic
} // namespace Npc
} // namespace Player

boost::shared_ptr<Player::Npc::BossSonic::Desire::BossSonicDesireBase>
fn_80337FE4(const boost::shared_ptr<Player::Npc::BossSonic::BossSonicWork> &work) {
    return boost::shared_ptr<Player::Npc::BossSonic::Desire::BossSonicDesireBase>(
        new Player::Npc::BossSonic::Desire::Dodge(work));
}
