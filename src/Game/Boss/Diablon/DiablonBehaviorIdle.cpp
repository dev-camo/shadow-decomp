/* Boss::Diablon::Behavior::Idle (class name from RTTI). File name, method names, and member
 * names are inferred. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Boss/Diablon/DiablonBehaviorBase.h"
#include "Game/Boss/Diablon/DiablonExecuter.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Math/Geometry.h"
#include "Game/Math/MinMax.h"
#include <cmath>

namespace Boss {
namespace Diablon {
namespace Behavior {

class Idle : public BehaviorBase {
  public:
    explicit Idle(const boost::shared_ptr<Diablon> &diablon);
    virtual ~Idle();
    virtual void Initialize(s32 previousId, const InitializeArgs &args);
    virtual void Exit(s32 nextId);
    virtual void Update(float dt);

    static boost::shared_ptr<BehaviorBase> Create(const boost::shared_ptr<Diablon> &diablon);
    static void OnExecuterCreate(Executer::Impl *impl);
    static void OnExecuterDestroy(Executer::Impl *impl);

    bool IsTargetRight();

    /* 0x14 */ float m_timer;
    /* 0x18 */ float m_turnDir;
    /* 0x1C */ float m_yawVel;
};
CHECK_SIZEOF(Boss::Diablon::Behavior::Idle, 0x20);

Idle::Idle(const boost::shared_ptr<Diablon> &diablon) : BehaviorBase(diablon, "Idle", Type::Idle) {}

Idle::~Idle() {}

/* Preconditions: m_diablon, m_diablon->m_executer, and m_diablon->m_params must be non-null. */
void Idle::Initialize(s32, const InitializeArgs &) {
    m_diablon->m_executer->SendAction(Parts::Action(Parts::Action::TYPE_IDLE));
    m_diablon->m_flags.Set(Diablon::FLAG_CHARGING);
    m_diablon->m_flags.Set(Diablon::FLAG_BARRIER_REQUESTED);
    m_diablon->m_flags.Set(Diablon::FLAG_PAUSE_DESIRE_SELECT);
    m_timer = m_diablon->m_params->idleTime;
    m_turnDir = 0.0f;
    m_yawVel = 0.0f;
}

/* Preconditions: m_diablon must be non-null. */
void Idle::Exit(s32) {
    m_diablon->m_flags.Reset(Diablon::FLAG_CHARGING);
    m_diablon->m_flags.Reset(Diablon::FLAG_BARRIER_REQUESTED);
    m_diablon->m_flags.Reset(Diablon::FLAG_PAUSE_DESIRE_SELECT);
}

/* Preconditions: m_diablon, m_diablon->m_executer, and m_diablon->m_params must be non-null;
 * Initialize() must have initialized m_timer, m_turnDir, and m_yawVel. */
void Idle::Update(float dt) {
    if (m_timer > 0.0f) {
        m_timer -= dt;
        if (m_diablon->m_flags.Test(Diablon::FLAG_BARRIER_HIT)) {
            m_diablon->m_flags.Reset(Diablon::FLAG_BARRIER_HIT);
            m_timer = Max(m_timer, m_diablon->m_params->idleBarrierHitMinTime);
        }
        if (m_timer <= 0.0f) {
            m_diablon->m_flags.Reset(Diablon::FLAG_PAUSE_DESIRE_SELECT);
        }
    }

    if (IsTargetRight()) {
        if (m_turnDir >= 0.0f) {
            m_diablon->m_executer->SendAction(
                Parts::ActionMove(Parts::ActionMove::DIRECTION_TURN_RIGHT));
            m_turnDir = -1.0f;
        }
    } else {
        if (m_turnDir <= 0.0f) {
            m_diablon->m_executer->SendAction(
                Parts::ActionMove(Parts::ActionMove::DIRECTION_TURN_LEFT));
            m_turnDir = 1.0f;
        }
    }

    float cosAngle = std::cos(DegreesToRadians(m_diablon->m_params->idleFacingHalfAngleDeg));
    if (m_diablon->GetTargetForwardDot() > cosAngle) {
        m_yawVel *= 0.5f;
    } else {
        const DiablonParams *params = m_diablon->m_params;
        float accel = DegreesToRadians(params->idleYawAccelDeg);
        float maxSpeed = DegreesToRadians(params->idleYawMaxSpeedDeg);
        m_yawVel += dt * (m_turnDir * accel);
        float negMaxSpeed = -maxSpeed;
        m_yawVel = Clamp(m_yawVel, negMaxSpeed, maxSpeed);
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
        Vector3 toTarget = target->m_position - m_diablon->m_position;
        Vector3 right(1.0f, 0.0f, 0.0f);
        right = RotateY(right, m_diablon->m_rotation.y);
        dot = Dot(toTarget, right);
    }
    return dot >= 0.0f;
}

boost::shared_ptr<BehaviorBase> Idle::Create(const boost::shared_ptr<Diablon> &diablon) {
    return boost::shared_ptr<BehaviorBase>(new Idle(diablon));
}

void Idle::OnExecuterCreate(Executer::Impl *) {}
void Idle::OnExecuterDestroy(Executer::Impl *) {}

const BehaviorDesc g_idleBehaviorDesc = {
    Idle::Create,
    Idle::OnExecuterCreate,
    Idle::OnExecuterDestroy,
};

} // namespace Behavior
} // namespace Diablon
} // namespace Boss
