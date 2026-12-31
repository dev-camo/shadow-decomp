/* Boss::Diablon::Desire::Move (class name from RTTI). File name, method names, and member
 * names are inferred. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Boss/Diablon/DiablonBehaviorBase.h"
#include "Game/Boss/Diablon/DiablonExecuter.h"
#include "Game/Boss/Diablon/DiablonDesireBase.h"
#include "Game/Math/AngleConversion.h"
#include <cmath>

namespace Boss {
namespace Diablon {
namespace Desire {

class Move : public DiablonDesireBase {
  public:
    explicit Move(const boost::shared_ptr<Diablon> &diablon);
    virtual ~Move();
    virtual void Update(float dt);
    virtual void OnSelect();

    bool IsTargetOutOfRange();
    bool IsTargetInCone() const;
};
CHECK_SIZEOF(Boss::Diablon::Desire::Move, 0x1C);

Move::Move(const boost::shared_ptr<Diablon> &diablon) : DiablonDesireBase(diablon, "Move", 0) {}

Move::~Move() {}

/* Preconditions: m_diablon and m_diablon->m_params must be non-null;
 * m_params->moveDesireFillTime (fill time) must be nonzero on the in-cone, out-of-range branch
 * (divided by without a zero check). */
void Move::Update(float dt) {
    if (!m_diablon->m_flags.Test(Diablon::FLAG_TO_UNDER)) {
        return;
    }
    if (IsTargetInCone()) {
        if (IsTargetOutOfRange()) {
            AddValue(dt / m_diablon->m_params->moveDesireFillTime);
        }
    } else if (m_value >= 1.0f) {
        m_value = 0.98f;
    }
}

/* Preconditions: m_diablon and m_diablon->m_executer must be non-null. */
void Move::OnSelect() {
    DiablonDesireBase::OnSelect();
    m_diablon->m_executer->ChangeBehavior(Behavior::InitializeArgs(Behavior::Type::Move));
    m_value = 0.0f;
}

/* Preconditions: m_diablon and m_diablon->m_params must be non-null. */
bool Move::IsTargetInCone() const {
    const DiablonParams *params = m_diablon->m_params;
    float dot = m_diablon->GetTargetForwardDot();
    return !(dot < std::cos(DegreesToRadians(params->moveConeHalfAngleDeg)));
}

/* Preconditions: m_diablon and m_diablon->m_params must be non-null. */
bool Move::IsTargetOutOfRange() {
    boost::shared_ptr<CharInfo> target = m_diablon->m_target.lock();
    const DiablonParams *params = m_diablon->m_params;
    if (!target) {
        return false;
    }
    float dist = m_diablon->GetTargetDistanceXZ();
    if (params->moveMaxDist < dist) {
        return true;
    }
    if (params->moveMinDist > dist) {
        return true;
    }
    return false;
}

boost::shared_ptr<DiablonDesireBase> CreateMove(const boost::shared_ptr<Diablon> &diablon) {
    return boost::shared_ptr<DiablonDesireBase>(new Move(diablon));
}

} // namespace Desire
} // namespace Diablon
} // namespace Boss
