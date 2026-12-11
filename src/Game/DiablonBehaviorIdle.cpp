/* Boss::Diablon::Behavior::Idle (class name from RTTI). File name, method names, and member
 * names are inferred. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/DiablonBehaviorBase.h"
#include "Game/AngleConversion.h"
#include "Game/fn_8040_vector_types.h"
#include <cmath>

namespace Boss {
namespace Diablon {
namespace Behavior {

class Idle : public BehaviorBase {
  public:
    explicit Idle(const boost::shared_ptr<Diablon> &diablon) : BehaviorBase(diablon, "Idle", 1) {}
    virtual ~Idle();
    virtual void Enter(s32 previousId, const InitializeArgs &args);
    virtual void Exit(s32 nextId);
    virtual void Update(float dt);

    bool IsTargetRight();

    /* 0x14 */ float m_timer;
    /* 0x18 */ float m_turnDir;
    /* 0x1C */ float m_yawVel;
};
CHECK_SIZEOF(Boss::Diablon::Behavior::Idle, 0x20);

Idle::~Idle() {}

/* Preconditions: m_diablon, m_diablon->field_0x68, and m_diablon->m_params must be non-null. */
void Idle::Enter(s32, const InitializeArgs &) {
    fn_802D9E4C(m_diablon->field_0x68, Parts::Action(0));
    m_diablon->field_0x88.Set(1);
    m_diablon->field_0x88.Set(3);
    m_diablon->field_0x88.Set(8);
    m_timer = m_diablon->m_params->field_0x0C;
    m_turnDir = 0.0f;
    m_yawVel = 0.0f;
}

/* Preconditions: m_diablon must be non-null. */
void Idle::Exit(s32) {
    m_diablon->field_0x88.Clear(1);
    m_diablon->field_0x88.Clear(3);
    m_diablon->field_0x88.Clear(8);
}

/* Preconditions: m_diablon, m_diablon->field_0x68, and m_diablon->m_params must be non-null;
 * Enter() must have initialized m_timer, m_turnDir, and m_yawVel. */
void Idle::Update(float dt) {
    if (m_timer > 0.0f) {
        m_timer -= dt;
        if (m_diablon->field_0x88.Test(5)) {
            m_diablon->field_0x88.Clear(5);
            m_timer = fn_80070494(m_timer, m_diablon->m_params->field_0x10);
        }
        if (m_timer <= 0.0f) {
            m_diablon->field_0x88.Clear(8);
        }
    }

    if (IsTargetRight()) {
        if (m_turnDir >= 0.0f) {
            fn_802D9E4C(m_diablon->field_0x68, Parts::ActionMove(2));
            m_turnDir = -1.0f;
        }
    } else {
        if (m_turnDir <= 0.0f) {
            fn_802D9E4C(m_diablon->field_0x68, Parts::ActionMove(3));
            m_turnDir = 1.0f;
        }
    }

    float cosAngle = std::cos(DegreesToRadians(m_diablon->m_params->field_0x14));
    if (fn_802D9570(m_diablon.get()) > cosAngle) {
        m_yawVel *= 0.5f;
    } else {
        const UnkDiablonParams_80558710 *params = m_diablon->m_params;
        float accel = DegreesToRadians(params->field_0x18);
        float maxSpeed = DegreesToRadians(params->field_0x1C);
        m_yawVel += dt * (m_turnDir * accel);
        float negMaxSpeed = -maxSpeed;
        m_yawVel = fn_80070460(m_yawVel, negMaxSpeed, maxSpeed);
    }

    m_diablon->m_rotation.y += m_yawVel * dt;
}

/* Preconditions: m_diablon must be non-null. */
bool Idle::IsTargetRight() {
    float dot;
    {
        boost::shared_ptr<CharInfo> target = m_diablon->m_target.lock();
        if (!target) {
            return true;
        }
        Fn8040Vector3 toTarget = target->m_position - m_diablon->m_position;
        Fn8040Vector3 right(1.0f, 0.0f, 0.0f);
        right = fn_8040D0AC(right, m_diablon->m_rotation.y);
        dot = fn_8040CF90(toTarget, right);
    }
    return dot >= 0.0f;
}

} // namespace Behavior
} // namespace Diablon
} // namespace Boss

extern "C" boost::shared_ptr<Boss::Diablon::Behavior::Idle>
fn_802D51D4(const boost::shared_ptr<Boss::Diablon::Diablon> &diablon) {
    return boost::shared_ptr<Boss::Diablon::Behavior::Idle>(
        new Boss::Diablon::Behavior::Idle(diablon));
}

extern "C" void fn_802D51D0(void) {}
extern "C" void fn_802D51CC(void) {}

struct UnkDiablonBehaviorDesc_80501798 {
    boost::shared_ptr<Boss::Diablon::Behavior::Idle> (*create)(
        const boost::shared_ptr<Boss::Diablon::Diablon> &);
    void (*fn1)(void);
    void (*fn2)(void);
};

extern const UnkDiablonBehaviorDesc_80501798 lbl_80501798 = {
    fn_802D51D4,
    fn_802D51D0,
    fn_802D51CC,
};
