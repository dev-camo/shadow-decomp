/* Boss::Diablon::Behavior::Beam (class name from RTTI). File name, method names, and member
 * names are inferred. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/DiablonBehaviorBase.h"
#include "Game/DiablonExecuter.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/UnkManager_80109D64.h"

namespace Boss {
namespace Diablon {
namespace Behavior {

class Beam : public BehaviorBase {
  public:
    explicit Beam(const boost::shared_ptr<Diablon> &diablon)
        : BehaviorBase(diablon, "Beam", Type::Beam) {}
    virtual ~Beam();
    virtual void Initialize(s32 previousId, const InitializeArgs &args);
    virtual void Exit(s32 nextId);
    virtual void Update(float dt);

    static boost::shared_ptr<BehaviorBase> Create(const boost::shared_ptr<Diablon> &diablon);
    static void OnExecuterCreate(Executer::Impl *impl);
    static void OnExecuterDestroy(Executer::Impl *impl);

    /* 0x14 */ bool m_active;
    /* 0x18 */ float m_timer;
    /* 0x1C */ s32 m_state;
};
CHECK_SIZEOF(Boss::Diablon::Behavior::Beam, 0x20);

Beam::~Beam() {}

/* Precondition: m_diablon must be non-null. */
void Beam::Initialize(s32, const InitializeArgs &) {
    m_diablon->m_flags.Set(Diablon::FLAG_PAUSE_DESIRE_UPDATE);
    m_active = false;
    m_state = 0;
}

/* Preconditions: m_diablon must be non-null; Initialize() must have initialized m_active. */
void Beam::Exit(s32) {
    m_diablon->m_flags.Reset(Diablon::FLAG_PAUSE_DESIRE_UPDATE);
    if (m_active && m_diablon->m_executer != 0) {
        Parts::Action action(Parts::Action::TYPE_BEAM_END);
        m_diablon->m_executer->SendAction(action);
    }
}

/* Preconditions: m_diablon, m_diablon->m_params, and m_diablon->m_executer must be non-null;
 * Initialize() must have initialized m_active and m_state (state 2 also requires m_timer
 * initialized by state 1). */
void Beam::Update(float dt) {
    switch (m_state) {
    case 0:
        m_diablon->m_executer->SendAction(Parts::Action(Parts::Action::TYPE_BEAM_START));
        m_active = true;
        ++m_state;
        break;
    case 1:
        if (m_diablon->m_flags.Test(Diablon::FLAG_BODY_MOTION_END)) {
            m_diablon->m_executer->SendAction(Parts::Action(Parts::Action::TYPE_BEAM_AIM));
            m_diablon->m_executer->SendAction(
                Parts::Action(Parts::Action::TYPE_CONSUME_BEAM_CHARGE));
            UnkManager_80109D64::Instance()->EntryMessage(m_diablon->m_params->beamMessageId, 0, 1,
                                                          0);
            m_timer = 0.0f;
            ++m_state;
        }
        break;
    case 2:
        m_timer += dt;
        if (m_timer >= m_diablon->m_params->beamSweepDuration &&
            m_diablon->m_flags.Test(Diablon::FLAG_BODY_MOTION_END)) {
            m_state = 100;
        }
        break;
    case 100:
        m_diablon->m_executer->SendAction(Parts::Action(Parts::Action::TYPE_BEAM_END));
        m_active = false;
        ++m_state;
        break;
    case 101:
        m_diablon->m_executer->ChangeBehavior(InitializeArgs(Type::Idle));
        ++m_state;
        break;
    }
}

boost::shared_ptr<BehaviorBase> Beam::Create(const boost::shared_ptr<Diablon> &diablon) {
    return boost::shared_ptr<BehaviorBase>(new Beam(diablon));
}

void Beam::OnExecuterCreate(Executer::Impl *) {}
void Beam::OnExecuterDestroy(Executer::Impl *) {}

const BehaviorDesc g_beamBehaviorDesc = {
    Beam::Create,
    Beam::OnExecuterCreate,
    Beam::OnExecuterDestroy,
};

} // namespace Behavior
} // namespace Diablon
} // namespace Boss
