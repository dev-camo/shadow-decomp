/* Boss::Diablon::Behavior::Move (class name from RTTI). File name, method names, and member
 * names are inferred. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Boss/Diablon/DiablonBehaviorBase.h"
#include "Game/Boss/Diablon/DiablonExecuter.h"
#include "Game/Math/Geometry.h"
#include <cmath>

namespace Boss {
namespace Diablon {
namespace Behavior {

class Move : public BehaviorBase {
  public:
    /* Values stored in m_state (names inferred from Initialize and Update; m_state stays s32 to
     * match ++m_state and four-byte word accesses in the PS2 release). */
    enum State { STATE_ACCELERATE = 0, STATE_DECELERATE = 1 };

    explicit Move(const boost::shared_ptr<Diablon> &diablon);
    virtual ~Move();
    virtual void Initialize(s32 previousId, const InitializeArgs &args);
    virtual void Exit(s32 nextId);
    virtual void Update(float dt);

    static boost::shared_ptr<BehaviorBase> Create(const boost::shared_ptr<Diablon> &diablon);
    static void OnExecuterCreate(Executer::Impl *impl);
    static void OnExecuterDestroy(Executer::Impl *impl);

    float GetTargetProjection();

    /* 0x14 */ Vector3 m_targetPos;
    /* 0x20 */ float m_dir;
    /* 0x24 */ s32 m_state; /* a State value (2 after STATE_DECELERATE finishes) */
};
CHECK_SIZEOF_GC(Boss::Diablon::Behavior::Move, 0x28);
CHECK_SIZEOF_PS2(Boss::Diablon::Behavior::Move, 0x40);

Move::Move(const boost::shared_ptr<Diablon> &diablon) : BehaviorBase(diablon, "Move", Type::Move) {}

Move::~Move() {}

/* Preconditions: m_diablon, m_diablon->m_params, m_diablon->m_executer, and the locked
 * m_diablon->m_target must be non-null (lock() result is dereferenced without a null check). */
void Move::Initialize(s32, const InitializeArgs &) {
    m_diablon->m_flags.Set(Diablon::FLAG_CHARGING);
    m_diablon->m_flags.Set(Diablon::FLAG_BARRIER_REQUESTED);
    m_diablon->m_flags.Set(Diablon::FLAG_PAUSE_DESIRE_SELECT);
    m_targetPos = m_diablon->m_target.lock()->m_position;
    float projection = GetTargetProjection();
    if (projection > m_diablon->m_params->moveApproachDist) {
        m_dir = 1.0f;
        Parts::ActionMove action(Parts::ActionMove::DIRECTION_APPROACH);
        m_diablon->m_executer->SendAction(action);
    } else {
        m_dir = -1.0f;
        Parts::ActionMove action(Parts::ActionMove::DIRECTION_RETREAT);
        m_diablon->m_executer->SendAction(action);
    }
    m_state = STATE_ACCELERATE;
}

/* Precondition: m_diablon must be non-null. */
void Move::Exit(s32) {
    m_diablon->m_flags.Reset(Diablon::FLAG_CHARGING);
    m_diablon->m_flags.Reset(Diablon::FLAG_BARRIER_REQUESTED);
    m_diablon->m_flags.Reset(Diablon::FLAG_PAUSE_DESIRE_SELECT);
}

/* Preconditions: m_diablon and m_diablon->m_params must be non-null; Initialize() must have
 * initialized m_targetPos, m_dir, and m_state; STATE_DECELERATE requires non-null
 * m_diablon->m_executer when velocity falls below the stop threshold. */
void Move::Update(float dt) {
    Vector3 dir(0.0f, 0.0f, -1.0f * m_dir);
    dir = RotateY(dir, m_diablon->m_rotation.y);
    switch (m_state) {
    case STATE_ACCELERATE: {
        m_diablon->m_acceleration = dir * m_diablon->m_params->moveAccel;
        float dist = GetTargetProjection();
        if (m_dir > 0.0f) {
            if (dist < m_diablon->m_params->moveApproachStopDist) {
                ++m_state;
            }
        } else {
            if (dist > m_diablon->m_params->moveRetreatStopDist) {
                ++m_state;
            }
        }
        break;
    }
    case STATE_DECELERATE:
        if (m_diablon->m_velocity.LengthSquared() < 9.0f) {
            m_diablon->m_velocity.Clear();
            m_diablon->m_executer->ChangeBehavior(InitializeArgs(Type::Idle));
            ++m_state;
        }
        break;
    }
    IntegrateMotion(&m_diablon->m_position, &m_diablon->m_velocity, &m_diablon->m_acceleration,
                    m_diablon->m_params->moveDrag, dt);
    m_diablon->m_acceleration.Clear();
}

/* Precondition: m_diablon must be non-null. */
float Move::GetTargetProjection() {
    Vector3 diff = m_targetPos - m_diablon->m_position;
    diff.y = 0.0f;
    Vector3 forward(0.0f, 0.0f, -1.0f);
    forward = RotateY(forward, m_diablon->m_rotation.y);
    return std::fabs(Dot(forward, diff));
}

boost::shared_ptr<BehaviorBase> Move::Create(const boost::shared_ptr<Diablon> &diablon) {
    return boost::shared_ptr<BehaviorBase>(new Move(diablon));
}

void Move::OnExecuterCreate(Executer::Impl *) {}
void Move::OnExecuterDestroy(Executer::Impl *) {}

const BehaviorDesc g_moveBehaviorDesc = {
    Move::Create,
    Move::OnExecuterCreate,
    Move::OnExecuterDestroy,
};

} // namespace Behavior
} // namespace Diablon
} // namespace Boss
