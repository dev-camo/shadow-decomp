/* Boss::Diablon::Desire::Bomb (class name from RTTI). File name, method names, and member
 * names are inferred. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Boss/Diablon/DiablonBehaviorBase.h"
#include "Game/Boss/Diablon/DiablonExecuter.h"
#include "Game/Boss/Diablon/DiablonDesireBase.h"

namespace Boss {
namespace Diablon {
namespace Desire {

class Bomb : public DiablonDesireBase {
  public:
    explicit Bomb(const boost::shared_ptr<Diablon> &diablon);
    virtual ~Bomb();
    virtual void Update(float dt);
    virtual void OnSelect();

    bool IsTargetInRange();
};
CHECK_SIZEOF(Boss::Diablon::Desire::Bomb, 0x1C);

Bomb::Bomb(const boost::shared_ptr<Diablon> &diablon) : DiablonDesireBase(diablon, "Bomb", 3) {}

Bomb::~Bomb() {}

/* Preconditions: m_diablon and m_diablon->m_params must be non-null;
 * m_params->bombDesireFillTime (fill time) must be nonzero on the active branch (divided by
 * without a zero check). */
void Bomb::Update(float dt) {
    if (m_diablon->m_chargeLevel >= 5 && IsTargetInRange()) {
        boost::shared_ptr<CharInfo> target = m_diablon->m_target.lock();
        if (target) {
            AddValue(dt / m_diablon->m_params->bombDesireFillTime);
        }
    }
}

/* Preconditions: m_diablon and m_diablon->m_executer must be non-null. */
void Bomb::OnSelect() {
    DiablonDesireBase::OnSelect();
    m_diablon->m_executer->ChangeBehavior(Behavior::InitializeArgs(Behavior::Type::Bomb));
    m_value = 0.0f;
}

/* Preconditions: m_diablon and m_diablon->m_params must be non-null. */
bool Bomb::IsTargetInRange() {
    boost::shared_ptr<CharInfo> target = m_diablon->m_target.lock();
    const DiablonParams *params = m_diablon->m_params;
    if (!target) {
        return false;
    }
    float dist = m_diablon->GetTargetDistanceXZ();
    if (params->bombMinDist > dist || params->bombMaxDist < dist) {
        return false;
    }
    return true;
}

boost::shared_ptr<DiablonDesireBase> CreateBomb(const boost::shared_ptr<Diablon> &diablon) {
    return boost::shared_ptr<DiablonDesireBase>(new Bomb(diablon));
}

} // namespace Desire
} // namespace Diablon
} // namespace Boss
