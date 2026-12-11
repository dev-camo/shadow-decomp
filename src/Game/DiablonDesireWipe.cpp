/* Boss::Diablon::Desire::Wipe (class name from RTTI). File name, method names, and member
 * names are inferred. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/DiablonBehaviorBase.h"
#include "Game/DiablonDesireBase.h"
#include "Game/AngleConversion.h"
#include <cmath>

namespace Boss {
namespace Diablon {
namespace Desire {

class Wipe : public DiablonDesireBase {
  public:
    explicit Wipe(const boost::shared_ptr<Diablon> &diablon)
        : DiablonDesireBase(diablon, "Wipe", 1) {}
    virtual ~Wipe();
    virtual void Update(float dt);
    virtual void OnSelect();

    bool IsTargetInRangeAndCone();
};
CHECK_SIZEOF(Boss::Diablon::Desire::Wipe, 0x1C);

Wipe::~Wipe() {}

/* Preconditions: m_diablon and m_diablon->m_params must be non-null; m_params->field_0x80 (fill
 * time) must be nonzero on the in-range-and-cone branch (divided by without a zero check). */
void Wipe::Update(float dt) {
    if (!m_diablon->field_0x88.Test(0)) {
        m_value = 0.0f;
        return;
    }
    if (IsTargetInRangeAndCone()) {
        AddValue(dt / m_diablon->m_params->field_0x80);
    } else {
        m_value = 0.0f;
    }
}

/* Preconditions: m_diablon and m_diablon->field_0x68 must be non-null. */
void Wipe::OnSelect() {
    DiablonDesireBase::OnSelect();
    fn_802D9ED8(m_diablon->field_0x68, Behavior::InitializeArgs(5));
    m_value = 0.0f;
}

/* Preconditions: m_diablon and m_diablon->m_params must be non-null. */
bool Wipe::IsTargetInRangeAndCone() {
    boost::shared_ptr<CharInfo> target = m_diablon->m_target.lock();
    const UnkDiablonParams_80558710 *params = m_diablon->m_params;
    if (!target) {
        return false;
    }
    float dist = fn_802D94B8(m_diablon.get());
    if (params->field_0x88 > dist || params->field_0x8C < dist) {
        return false;
    }
    float dot = fn_802D9570(m_diablon.get());
    if (dot < std::cos(params->field_0x84 * (lbl_805FAD38 / 180.0f))) {
        return false;
    }
    return true;
}

} // namespace Desire
} // namespace Diablon
} // namespace Boss

extern "C" boost::shared_ptr<Boss::Diablon::Desire::DiablonDesireBase>
fn_802E8434(const boost::shared_ptr<Boss::Diablon::Diablon> &diablon) {
    return boost::shared_ptr<Boss::Diablon::Desire::DiablonDesireBase>(
        new Boss::Diablon::Desire::Wipe(diablon));
}
