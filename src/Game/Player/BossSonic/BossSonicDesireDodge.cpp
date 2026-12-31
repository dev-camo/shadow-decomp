/* Player::Npc::BossSonic::Desire::Dodge (class name from RTTI). The file name is inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Player/BossSonic/BossSonicDesireBase.h"
#include "Game/Player/BossSonic/BossSonicControlRestart.h"

namespace Player {
namespace Npc {
namespace BossSonic {
namespace Desire {

/* Fills while BossSonicWork::FLAG_DODGE is set in m_work->m_flags (behaviour from Update; method
 * names are inferred). Unchecked contract: m_work is never null. */
class Dodge : public BossSonicDesireBase {
  public:
    explicit Dodge(const boost::shared_ptr<BossSonicWork> &work);
    virtual ~Dodge();
    virtual void Update(float dt);
    virtual void OnSelect();
};
CHECK_SIZEOF(Dodge, 0x1C);

Dodge::Dodge(const boost::shared_ptr<BossSonicWork> &work)
    : BossSonicDesireBase(work, "Dodge", 3) {}

Dodge::~Dodge() {}

/* While FLAG_DODGE is set, adds 1 per update (dt is not used), so the desire is full after one
 * update. */
void Dodge::Update(float dt) {
    if (m_work->TestFlag(BossSonicWork::FLAG_DODGE)) {
        m_value += 1.0f;
    }
}

/* Consumes FLAG_DODGE: when it is set, resets it and requests ACTION_DODGE in m_state. Then
 * empties the desire. */
void Dodge::OnSelect() {
    BossSonicDesireBase::OnSelect();
    if (m_work->TestFlag(BossSonicWork::FLAG_DODGE)) {
        m_work->ResetFlag(BossSonicWork::FLAG_DODGE);
        m_work->m_state.Request(WorkState::ACTION_DODGE);
    }
    m_value = 0.0f;
}

boost::shared_ptr<BossSonicDesireBase> CreateDodge(const boost::shared_ptr<BossSonicWork> &work) {
    return boost::shared_ptr<BossSonicDesireBase>(new Dodge(work));
}

} // namespace Desire
} // namespace BossSonic
} // namespace Npc
} // namespace Player
