/* Boss::Diablon::Desire::Wipe (class name from RTTI). File name, method names, and member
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

class Wipe : public DiablonDesireBase {
  public:
    explicit Wipe(const boost::shared_ptr<Diablon> &diablon);
    virtual ~Wipe();
    virtual void Update(float dt);
    virtual void OnSelect();

    bool IsTargetInRangeAndCone();
};
CHECK_SIZEOF(Boss::Diablon::Desire::Wipe, 0x1C);

Wipe::Wipe(const boost::shared_ptr<Diablon> &diablon) : DiablonDesireBase(diablon, "Wipe", 1) {}

Wipe::~Wipe() {}

/* Preconditions: m_diablon and m_diablon->m_params must be non-null;
 * m_params->wipeDesireFillTime (fill time) must be nonzero on the in-range-and-cone branch
 * (divided by without a zero check). */
void Wipe::Update(float dt) {
    if (!m_diablon->m_flags.Test(Diablon::FLAG_TO_UNDER)) {
        m_value = 0.0f;
        return;
    }
    if (IsTargetInRangeAndCone()) {
        AddValue(dt / m_diablon->m_params->wipeDesireFillTime);
    } else {
        m_value = 0.0f;
    }
}

/* Preconditions: m_diablon and m_diablon->m_executer must be non-null. */
void Wipe::OnSelect() {
    DiablonDesireBase::OnSelect();
    m_diablon->m_executer->ChangeBehavior(Behavior::InitializeArgs(Behavior::Type::Wipe));
    m_value = 0.0f;
}

/* Preconditions: m_diablon and m_diablon->m_params must be non-null. */
bool Wipe::IsTargetInRangeAndCone() {
    boost::shared_ptr<CharInfo> target = m_diablon->m_target.lock();
    const DiablonParams *params = m_diablon->m_params;
    if (!target) {
        return false;
    }
    float dist = m_diablon->GetTargetDistanceXZ();
    if (params->wipeMinDist > dist || params->wipeMaxDist < dist) {
        return false;
    }
    float dot = m_diablon->GetTargetForwardDot();
    if (dot < std::cos(DegreesToRadians(params->wipeConeHalfAngleDeg))) {
        return false;
    }
    return true;
}

boost::shared_ptr<DiablonDesireBase> CreateWipe(const boost::shared_ptr<Diablon> &diablon) {
    return boost::shared_ptr<DiablonDesireBase>(new Wipe(diablon));
}

} // namespace Desire
} // namespace Diablon
} // namespace Boss
