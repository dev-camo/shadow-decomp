/* Boss::Diablon::Behavior::Bomb (class name from RTTI). File name, method names, and member
 * names are inferred. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/DiablonBehaviorBase.h"
#include "Game/UnkActor_800740E4.h"

namespace Boss {
namespace Diablon {
namespace Behavior {

class Bomb : public BehaviorBase {
  public:
    explicit Bomb(const boost::shared_ptr<Diablon> &diablon) : BehaviorBase(diablon, "Bomb", 3) {}
    virtual ~Bomb();
    virtual void Enter(s32 previousId, const InitializeArgs &args);
    virtual void Exit(s32 nextId);
    virtual void Update(float dt);

    /* 0x14 */ bool m_active;
    /* 0x18 */ float m_timer;
    /* 0x1C */ s32 m_state;
};
CHECK_SIZEOF(Boss::Diablon::Behavior::Bomb, 0x20);

Bomb::~Bomb() {}

/* Precondition: m_diablon must be non-null. */
void Bomb::Enter(s32, const InitializeArgs &) {
    m_diablon->field_0x88.Set(7);
    m_active = false;
    m_state = 0;
}

/* Preconditions: m_diablon must be non-null; Enter() must have initialized m_active. */
void Bomb::Exit(s32) {
    m_diablon->field_0x88.Clear(7);
    if (m_active && m_diablon->field_0x68 != 0) {
        Parts::Action action(10);
        fn_802D9E4C(m_diablon->field_0x68, action);
    }
}

/* Preconditions: m_diablon, m_diablon->m_params, and m_diablon->field_0x68 must be non-null;
 * Enter() must have initialized m_active and m_state (state 2 also requires m_timer initialized
 * by state 1). */
void Bomb::Update(float dt) {
    switch (m_state) {
    case 0:
        fn_802D9E4C(m_diablon->field_0x68, Parts::Action(8));
        m_active = true;
        fn_801FAF00(fn_80109D64(), m_diablon->m_params->field_0xB4, 0, 1, 0);
        ++m_state;
        break;
    case 1:
        if (m_diablon->field_0x88.Test(4)) {
            fn_802D9E4C(m_diablon->field_0x68, Parts::Action(9));
            fn_802D9E4C(m_diablon->field_0x68, Parts::Action(14));
            m_timer = 0.0f;
            ++m_state;
        }
        break;
    case 2:
        m_timer += dt;
        if (m_timer >= m_diablon->m_params->field_0x74 && m_diablon->field_0x88.Test(4)) {
            m_state = 100;
        }
        break;
    case 100:
        fn_802D9E4C(m_diablon->field_0x68, Parts::Action(10));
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

extern "C" boost::shared_ptr<Boss::Diablon::Behavior::Bomb>
fn_802E6864(const boost::shared_ptr<Boss::Diablon::Diablon> &diablon) {
    return boost::shared_ptr<Boss::Diablon::Behavior::Bomb>(
        new Boss::Diablon::Behavior::Bomb(diablon));
}

extern "C" void fn_802E6860(void) {}
extern "C" void fn_802E685C(void) {}

struct UnkDiablonBehaviorDesc_80507140 {
    boost::shared_ptr<Boss::Diablon::Behavior::Bomb> (*create)(
        const boost::shared_ptr<Boss::Diablon::Diablon> &);
    void (*fn1)(void);
    void (*fn2)(void);
};

extern const UnkDiablonBehaviorDesc_80507140 lbl_80507140 = {
    fn_802E6864,
    fn_802E6860,
    fn_802E685C,
};
