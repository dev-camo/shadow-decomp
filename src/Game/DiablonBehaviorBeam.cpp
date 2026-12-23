/* Boss::Diablon::Behavior::Beam (class name from RTTI). File name, method names, and member
 * names are inferred. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/DiablonBehaviorBase.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/UnkManager_80109D64.h"

namespace Boss {
namespace Diablon {
namespace Behavior {

class Beam : public BehaviorBase {
  public:
    explicit Beam(const boost::shared_ptr<Diablon> &diablon) : BehaviorBase(diablon, "Beam", 4) {}
    virtual ~Beam();
    virtual void Initialize(s32 previousId, const InitializeArgs &args);
    virtual void Exit(s32 nextId);
    virtual void Update(float dt);

    /* 0x14 */ bool m_active;
    /* 0x18 */ float m_timer;
    /* 0x1C */ s32 m_state;
};
CHECK_SIZEOF(Boss::Diablon::Behavior::Beam, 0x20);

Beam::~Beam() {}

/* Precondition: m_diablon must be non-null. */
void Beam::Initialize(s32, const InitializeArgs &) {
    m_diablon->field_0x88.Set(7);
    m_active = false;
    m_state = 0;
}

/* Preconditions: m_diablon must be non-null; Initialize() must have initialized m_active. */
void Beam::Exit(s32) {
    m_diablon->field_0x88.Reset(7);
    if (m_active && m_diablon->field_0x68 != 0) {
        Parts::Action action(7);
        fn_802D9E4C(m_diablon->field_0x68, action);
    }
}

/* Preconditions: m_diablon, m_diablon->m_params, and m_diablon->field_0x68 must be non-null;
 * Initialize() must have initialized m_active and m_state (state 2 also requires m_timer
 * initialized by state 1). */
void Beam::Update(float dt) {
    switch (m_state) {
    case 0:
        fn_802D9E4C(m_diablon->field_0x68, Parts::Action(5));
        m_active = true;
        ++m_state;
        break;
    case 1:
        if (m_diablon->field_0x88.Test(4)) {
            fn_802D9E4C(m_diablon->field_0x68, Parts::Action(6));
            fn_802D9E4C(m_diablon->field_0x68, Parts::Action(13));
            UnkManager_80109D64::Instance()->EntryMessage(m_diablon->m_params->field_0xB0, 0, 1, 0);
            m_timer = 0.0f;
            ++m_state;
        }
        break;
    case 2:
        m_timer += dt;
        if (m_timer >= m_diablon->m_params->field_0x58 && m_diablon->field_0x88.Test(4)) {
            m_state = 100;
        }
        break;
    case 100:
        fn_802D9E4C(m_diablon->field_0x68, Parts::Action(7));
        m_active = false;
        ++m_state;
        break;
    case 101:
        fn_802D9ED8(m_diablon->field_0x68, InitializeArgs(1));
        ++m_state;
        break;
    }
}

} // namespace Behavior
} // namespace Diablon
} // namespace Boss

extern "C" boost::shared_ptr<Boss::Diablon::Behavior::BehaviorBase>
fn_802E625C(const boost::shared_ptr<Boss::Diablon::Diablon> &diablon) {
    return boost::shared_ptr<Boss::Diablon::Behavior::BehaviorBase>(
        new Boss::Diablon::Behavior::Beam(diablon));
}

extern "C" void fn_802E6258(Boss::Diablon::UnkExecuterState_802DA530 *) {}
extern "C" void fn_802E6254(Boss::Diablon::UnkExecuterState_802DA530 *) {}

const UnkDiablonBehaviorDesc_80501798 lbl_80507018 = {
    fn_802E625C,
    fn_802E6258,
    fn_802E6254,
};
