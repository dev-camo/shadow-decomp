/* Boss::Diablon::Desire::Beam (class name from RTTI). File name, method names, and member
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

class Beam : public DiablonDesireBase {
  public:
    explicit Beam(const boost::shared_ptr<Diablon> &diablon);
    virtual ~Beam();
    virtual void Update(float dt);
    virtual void OnSelect();

    bool IsTargetInRange();
    bool IsTargetInCone() const;
};
CHECK_SIZEOF(Boss::Diablon::Desire::Beam, 0x1C);

Beam::Beam(const boost::shared_ptr<Diablon> &diablon) : DiablonDesireBase(diablon, "Beam", 2) {}

Beam::~Beam() {}

/* Preconditions: m_diablon and m_diablon->m_params must be non-null;
 * m_params->beamDesireFillTimeUnder and m_params->beamDesireFillTimeNormal (fill times) must be
 * nonzero on the in-cone, in-range branch (divided by without a zero check). */
void Beam::Update(float dt) {
    if (m_diablon->m_chargeLevel <= 0) {
        m_value = 0.0f;
        return;
    }
    if (m_diablon->m_chargeLevel >= 5 || !IsTargetInCone()) {
        if (m_value >= 1.0f) {
            m_value = 0.98f;
        }
        return;
    }
    if (IsTargetInRange()) {
        float fillTime = m_diablon->m_flags.Test(Diablon::FLAG_TO_UNDER)
                             ? m_diablon->m_params->beamDesireFillTimeUnder
                             : m_diablon->m_params->beamDesireFillTimeNormal;
        m_value += dt / fillTime;
    }
}

/* Preconditions: m_diablon and m_diablon->m_executer must be non-null. */
void Beam::OnSelect() {
    DiablonDesireBase::OnSelect();
    m_diablon->m_executer->ChangeBehavior(Behavior::InitializeArgs(Behavior::Type::Beam));
    m_value = 0.0f;
}

/* Preconditions: m_diablon and m_diablon->m_params must be non-null. */
bool Beam::IsTargetInCone() const {
    const DiablonParams *params = m_diablon->m_params;
    float dot = m_diablon->GetTargetForwardDot();
    return !(dot < std::cos(DegreesToRadians(params->beamConeHalfAngleDeg)));
}

/* Preconditions: m_diablon and m_diablon->m_params must be non-null. */
bool Beam::IsTargetInRange() {
    boost::shared_ptr<CharInfo> target = m_diablon->m_target.lock();
    const DiablonParams *params = m_diablon->m_params;
    if (!target) {
        return false;
    }
    float dist = m_diablon->GetTargetDistanceXZ();
    if (params->beamMaxDist < dist) {
        return false;
    }
    if (m_diablon->m_flags.Test(Diablon::FLAG_TO_UNDER)) {
        if (params->beamMinDistUnder > dist) {
            return false;
        }
    } else if (params->beamMinTargetYNormal > target->m_position.y) {
        return false;
    }
    return true;
}

boost::shared_ptr<DiablonDesireBase> CreateBeam(const boost::shared_ptr<Diablon> &diablon) {
    return boost::shared_ptr<DiablonDesireBase>(new Beam(diablon));
}

} // namespace Desire
} // namespace Diablon
} // namespace Boss
