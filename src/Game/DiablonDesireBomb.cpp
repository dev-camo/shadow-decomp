/* Boss::Diablon::Desire::Bomb (class name from RTTI). File name, method names, and member
 * names are inferred. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/DiablonBehaviorBase.h"
#include "Game/DiablonDesireBase.h"

namespace Boss {
namespace Diablon {
namespace Desire {

class Bomb : public DiablonDesireBase {
  public:
    explicit Bomb(const boost::shared_ptr<Diablon> &diablon)
        : DiablonDesireBase(diablon, "Bomb", 3) {}
    virtual ~Bomb();
    virtual void Update(float dt);
    virtual void OnSelect();

    bool IsTargetInRange();
};
CHECK_SIZEOF(Boss::Diablon::Desire::Bomb, 0x1C);

Bomb::~Bomb() {}

/* Preconditions: m_diablon and m_diablon->m_params must be non-null; m_params->field_0x6C (fill
 * time) must be nonzero on the active branch (divided by without a zero check). */
void Bomb::Update(float dt) {
    if (m_diablon->field_0xD0 >= 5 && IsTargetInRange()) {
        boost::shared_ptr<CharInfo> target = m_diablon->m_target.lock();
        if (target) {
            AddValue(dt / m_diablon->m_params->field_0x6C);
        }
    }
}

/* Preconditions: m_diablon and m_diablon->field_0x68 must be non-null. */
void Bomb::OnSelect() {
    DiablonDesireBase::OnSelect();
    fn_802D9ED8(m_diablon->field_0x68, Behavior::InitializeArgs(3));
    m_value = 0.0f;
}

/* Preconditions: m_diablon and m_diablon->m_params must be non-null. */
bool Bomb::IsTargetInRange() {
    boost::shared_ptr<CharInfo> target = m_diablon->m_target.lock();
    const UnkDiablonParams_80558710 *params = m_diablon->m_params;
    if (!target) {
        return false;
    }
    float dist = fn_802D94B8(m_diablon.get());
    if (params->field_0x78 > dist || params->field_0x7C < dist) {
        return false;
    }
    return true;
}

} // namespace Desire
} // namespace Diablon
} // namespace Boss

extern "C" boost::shared_ptr<Boss::Diablon::Desire::DiablonDesireBase>
fn_802E798C(const boost::shared_ptr<Boss::Diablon::Diablon> &diablon) {
    return boost::shared_ptr<Boss::Diablon::Desire::DiablonDesireBase>(
        new Boss::Diablon::Desire::Bomb(diablon));
}
