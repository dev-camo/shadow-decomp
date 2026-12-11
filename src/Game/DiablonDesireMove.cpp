/* Boss::Diablon::Desire::Move (class name from RTTI). File name, method names, and member
 * names are inferred. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/DiablonBehaviorBase.h"
#include "Game/DiablonDesireBase.h"
#include "Game/AngleConversion.h"
#include <cmath>

namespace Boss {
namespace Diablon {
namespace Desire {

class Move : public DiablonDesireBase {
  public:
    explicit Move(const boost::shared_ptr<Diablon> &diablon)
        : DiablonDesireBase(diablon, "Move", 0) {}
    virtual ~Move();
    virtual void Update(float dt);
    virtual void OnSelect();

    bool IsTargetOutOfRange();
    bool IsTargetInCone() const;
};
CHECK_SIZEOF(Boss::Diablon::Desire::Move, 0x1C);

Move::~Move() {}

/* Preconditions: m_diablon and m_diablon->m_params must be non-null; m_params->field_0x20 (fill
 * time) must be nonzero on the in-cone, out-of-range branch (divided by without a zero check). */
void Move::Update(float dt) {
    if (m_diablon->field_0x88.Test(0)) {
        if (IsTargetInCone()) {
            if (IsTargetOutOfRange()) {
                AddValue(dt / m_diablon->m_params->field_0x20);
            }
        } else if (m_value >= 1.0f) {
            m_value = 0.98f;
        }
    }
}

/* Preconditions: m_diablon and m_diablon->field_0x68 must be non-null. */
void Move::OnSelect() {
    DiablonDesireBase::OnSelect();
    fn_802D9ED8(m_diablon->field_0x68, Behavior::InitializeArgs(2));
    m_value = 0.0f;
}

/* Preconditions: m_diablon and m_diablon->m_params must be non-null. */
bool Move::IsTargetInCone() const {
    const UnkDiablonParams_80558710 *params = m_diablon->m_params;
    float dot = fn_802D9570(m_diablon.get());
    return !(dot < std::cos(params->field_0x38 * (lbl_805FAD38 / 180.0f)));
}

/* Preconditions: m_diablon and m_diablon->m_params must be non-null. */
bool Move::IsTargetOutOfRange() {
    boost::shared_ptr<CharInfo> target = m_diablon->m_target.lock();
    const UnkDiablonParams_80558710 *params = m_diablon->m_params;
    if (!target) {
        return false;
    }
    float dist = fn_802D94B8(m_diablon.get());
    if (params->field_0x40 < dist) {
        return true;
    }
    if (params->field_0x3C > dist) {
        return true;
    }
    return false;
}

} // namespace Desire
} // namespace Diablon
} // namespace Boss

extern "C" boost::shared_ptr<Boss::Diablon::Desire::DiablonDesireBase>
fn_8031C074(const boost::shared_ptr<Boss::Diablon::Diablon> &diablon) {
    return boost::shared_ptr<Boss::Diablon::Desire::DiablonDesireBase>(
        new Boss::Diablon::Desire::Move(diablon));
}
