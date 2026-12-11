/* Boss::Diablon::Behavior::Move (class name from RTTI). File name, method names, and member
 * names are inferred. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/DiablonBehaviorBase.h"
#include "Game/fn_8040_vector_types.h"

namespace Boss {
namespace Diablon {
namespace Behavior {

class Move : public BehaviorBase {
  public:
    explicit Move(const boost::shared_ptr<Diablon> &diablon);
    virtual ~Move();
    virtual void Enter(s32 previousId, const InitializeArgs &args);
    virtual void Exit(s32 nextId);
    virtual void Update(float dt);

    float GetTargetProjection();

    /* 0x14 */ Fn8040Vector3 m_targetPos;
    /* 0x20 */ float m_dir;
    /* 0x24 */ s32 m_state;
};
CHECK_SIZEOF(Boss::Diablon::Behavior::Move, 0x28);

Move::Move(const boost::shared_ptr<Diablon> &diablon) : BehaviorBase(diablon, "Move", 2) {}

Move::~Move() {}

/* Preconditions: m_diablon, m_diablon->m_params, m_diablon->field_0x68, and the locked
 * m_diablon->m_target must be non-null (lock() result is dereferenced without a null check). */
void Move::Enter(s32, const InitializeArgs &) {
    m_diablon->field_0x88.Set(1);
    m_diablon->field_0x88.Set(3);
    m_diablon->field_0x88.Set(8);
    m_targetPos = m_diablon->m_target.lock()->m_position;
    if (GetTargetProjection() > m_diablon->m_params->field_0x30) {
        m_dir = 1.0f;
        Parts::ActionMove action(0);
        fn_802D9E4C(m_diablon->field_0x68, action);
    } else {
        m_dir = -1.0f;
        Parts::ActionMove action(1);
        fn_802D9E4C(m_diablon->field_0x68, action);
    }
    m_state = 0;
}

/* Precondition: m_diablon must be non-null. */
void Move::Exit(s32) {
    m_diablon->field_0x88.Clear(1);
    m_diablon->field_0x88.Clear(3);
    m_diablon->field_0x88.Clear(8);
}

/* Preconditions: m_diablon and m_diablon->m_params must be non-null; Enter() must have initialized
 * m_targetPos, m_dir, and m_state; state 1 requires non-null m_diablon->field_0x68 when velocity
 * falls below the stop threshold. */
void Move::Update(float dt) {
    Fn8040Vector3 dir(0.0f, 0.0f, -1.0f * m_dir);
    dir = fn_8040D0AC(dir, m_diablon->m_rotation.y);
    switch (m_state) {
    case 0: {
        m_diablon->field_0x24 = dir * m_diablon->m_params->field_0x24;
        float dist = GetTargetProjection();
        if (m_dir > 0.0f) {
            if (dist < m_diablon->m_params->field_0x2C) {
                ++m_state;
            }
        } else {
            if (dist > m_diablon->m_params->field_0x34) {
                ++m_state;
            }
        }
        break;
    }
    case 1:
        if (fn_8040CF2C(m_diablon->field_0x18) < 9.0f) {
            fn_8040CE60(&m_diablon->field_0x18);
            fn_802D9ED8(m_diablon->field_0x68, InitializeArgs(1));
            ++m_state;
        }
        break;
    }
    fn_804103E8(&m_diablon->m_position, &m_diablon->field_0x18, &m_diablon->field_0x24,
                m_diablon->m_params->field_0x28, dt);
    fn_8040CE60(&m_diablon->field_0x24);
}

/* Precondition: m_diablon must be non-null. */
float Move::GetTargetProjection() {
    Fn8040Vector3 diff = m_targetPos - m_diablon->m_position;
    diff.y = 0.0f;
    Fn8040Vector3 forward(0.0f, 0.0f, -1.0f);
    forward = fn_8040D0AC(forward, m_diablon->m_rotation.y);
    return fn_8000A980(fn_8040CF90(forward, diff));
}

} // namespace Behavior
} // namespace Diablon
} // namespace Boss

extern "C" boost::shared_ptr<Boss::Diablon::Behavior::Move>
fn_8031B9B8(const boost::shared_ptr<Boss::Diablon::Diablon> &diablon) {
    return boost::shared_ptr<Boss::Diablon::Behavior::Move>(
        new Boss::Diablon::Behavior::Move(diablon));
}

extern "C" void fn_8031B9B4(void) {}
extern "C" void fn_8031B9B0(void) {}

struct UnkDiablonBehaviorDesc_8050CCF0 {
    boost::shared_ptr<Boss::Diablon::Behavior::Move> (*create)(
        const boost::shared_ptr<Boss::Diablon::Diablon> &);
    void (*fn1)(void);
    void (*fn2)(void);
};

extern const UnkDiablonBehaviorDesc_8050CCF0 lbl_8050CCF0 = {
    fn_8031B9B8,
    fn_8031B9B4,
    fn_8031B9B0,
};
