/* Boss::Diablon::Desire::Beam (class name from RTTI). File name, method names, and member
 * names are inferred. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/DiablonBehaviorBase.h"
#include "Game/DiablonDesireBase.h"
#include "Game/AngleConversion.h"
#include <cmath>

namespace Boss {
namespace Diablon {
namespace Desire {

class Beam : public DiablonDesireBase {
  public:
    explicit Beam(const boost::shared_ptr<Diablon> &diablon)
        : DiablonDesireBase(diablon, "Beam", 2) {}
    virtual ~Beam();
    virtual void Update(float dt);
    virtual void OnSelect();

    bool IsTargetInRange();
    bool IsTargetInCone() const;
};
CHECK_SIZEOF(Boss::Diablon::Desire::Beam, 0x1C);

Beam::~Beam() {}

/* Preconditions: m_diablon and m_diablon->m_params must be non-null; m_params->field_0x44 and
 * m_params->field_0x48 (fill times) must be nonzero on the in-cone, in-range branch (divided by
 * without a zero check). */
void Beam::Update(float dt) {
    if (m_diablon->field_0xD0 <= 0) {
        m_value = 0.0f;
        return;
    }
    if (m_diablon->field_0xD0 >= 5 || !IsTargetInCone()) {
        if (m_value >= 1.0f) {
            m_value = 0.98f;
        }
        return;
    }
    if (IsTargetInRange()) {
        float fillTime = m_diablon->field_0x88.Test(0) ? m_diablon->m_params->field_0x44
                                                       : m_diablon->m_params->field_0x48;
        m_value += dt / fillTime;
    }
}

/* Preconditions: m_diablon and m_diablon->field_0x68 must be non-null. */
void Beam::OnSelect() {
    DiablonDesireBase::OnSelect();
    fn_802D9ED8(m_diablon->field_0x68, Behavior::InitializeArgs(4));
    m_value = 0.0f;
}

/* Preconditions: m_diablon and m_diablon->m_params must be non-null. */
bool Beam::IsTargetInCone() const {
    const UnkDiablonParams_80558710 *params = m_diablon->m_params;
    float dot = fn_802D9570(m_diablon.get());
    return !(dot < std::cos(params->field_0x5C * (lbl_805FAD38 / 180.0f)));
}

/* Preconditions: m_diablon and m_diablon->m_params must be non-null. */
bool Beam::IsTargetInRange() {
    boost::shared_ptr<CharInfo> target = m_diablon->m_target.lock();
    const UnkDiablonParams_80558710 *params = m_diablon->m_params;
    if (!target) {
        return false;
    }
    float dist = fn_802D94B8(m_diablon.get());
    if (params->field_0x64 < dist) {
        return false;
    }
    if (m_diablon->field_0x88.Test(0)) {
        if (params->field_0x60 > dist) {
            return false;
        }
    } else if (params->field_0x68 > target->m_position.y) {
        return false;
    }
    return true;
}

} // namespace Desire
} // namespace Diablon
} // namespace Boss

extern "C" boost::shared_ptr<Boss::Diablon::Desire::DiablonDesireBase>
fn_802E73BC(const boost::shared_ptr<Boss::Diablon::Diablon> &diablon) {
    return boost::shared_ptr<Boss::Diablon::Desire::DiablonDesireBase>(
        new Boss::Diablon::Desire::Beam(diablon));
}
