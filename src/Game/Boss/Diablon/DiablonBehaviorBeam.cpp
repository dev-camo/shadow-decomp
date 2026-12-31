/* Boss::Diablon::Behavior::Beam (class name from RTTI). File name, method names, and member
 * names are inferred. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Boss/Diablon/DiablonBehaviorBase.h"
#include "Game/Boss/Diablon/DiablonExecuter.h"
#include "Game/Common/MessageManager.h"

namespace Boss {
namespace Diablon {
namespace Behavior {

class Beam : public BehaviorBase {
  public:
    /* Values stored in m_state (names inferred from Initialize and Update; m_state stays s32 to
     * match ++m_state and four-byte word accesses in the PS2 release). */
    enum State {
        STATE_START = 0,
        STATE_WAIT_START = 1,
        STATE_SWEEP = 2,
        STATE_END = 100,
        STATE_FINISH = 101
    };

    explicit Beam(const boost::shared_ptr<Diablon> &diablon);
    virtual ~Beam();
    virtual void Initialize(s32 previousId, const InitializeArgs &args);
    virtual void Exit(s32 nextId);
    virtual void Update(float dt);

    static boost::shared_ptr<BehaviorBase> Create(const boost::shared_ptr<Diablon> &diablon);
    static void OnExecuterCreate(Executer::Impl *impl);
    static void OnExecuterDestroy(Executer::Impl *impl);

    /* 0x14 */ bool m_active;
    /* 0x18 */ float m_timer;
    /* 0x1C */ s32 m_state; /* a State value (102 after STATE_FINISH) */
};
CHECK_SIZEOF(Boss::Diablon::Behavior::Beam, 0x20);

Beam::Beam(const boost::shared_ptr<Diablon> &diablon) : BehaviorBase(diablon, "Beam", Type::Beam) {}

Beam::~Beam() {}

/* Precondition: m_diablon must be non-null. */
void Beam::Initialize(s32, const InitializeArgs &) {
    m_diablon->m_flags.Set(Diablon::FLAG_PAUSE_DESIRE_UPDATE);
    m_active = false;
    m_state = STATE_START;
}

/* Preconditions: m_diablon must be non-null; Initialize() must have initialized m_active. */
void Beam::Exit(s32) {
    m_diablon->m_flags.Reset(Diablon::FLAG_PAUSE_DESIRE_UPDATE);
    if (m_active && m_diablon->m_executer) {
        Parts::Action action(Parts::Action::TYPE_BEAM_END);
        m_diablon->m_executer->SendAction(action);
    }
}

/* Preconditions: m_diablon, m_diablon->m_params, and m_diablon->m_executer must be non-null;
 * Initialize() must have initialized m_active and m_state (STATE_SWEEP also requires m_timer
 * initialized by STATE_WAIT_START). */
void Beam::Update(float dt) {
    switch (m_state) {
    case STATE_START:
        m_diablon->m_executer->SendAction(Parts::Action(Parts::Action::TYPE_BEAM_START));
        m_active = true;
        ++m_state;
        break;
    case STATE_WAIT_START:
        if (m_diablon->m_flags.Test(Diablon::FLAG_BODY_MOTION_END)) {
            m_diablon->m_executer->SendAction(Parts::Action(Parts::Action::TYPE_BEAM_AIM));
            m_diablon->m_executer->SendAction(
                Parts::Action(Parts::Action::TYPE_CONSUME_BEAM_CHARGE));
            MessageManager *messages = MessageManager::Instance();
            messages->EntryMessage(m_diablon->m_params->beamMessageId, 0, 1, 0);
            m_timer = 0.0f;
            ++m_state;
        }
        break;
    case STATE_SWEEP:
        m_timer += dt;
        if (m_timer >= m_diablon->m_params->beamSweepDuration &&
            m_diablon->m_flags.Test(Diablon::FLAG_BODY_MOTION_END)) {
            m_state = STATE_END;
        }
        break;
    case STATE_END:
        m_diablon->m_executer->SendAction(Parts::Action(Parts::Action::TYPE_BEAM_END));
        m_active = false;
        ++m_state;
        break;
    case STATE_FINISH:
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
