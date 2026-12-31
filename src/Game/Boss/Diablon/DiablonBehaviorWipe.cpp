/* Boss::Diablon::Behavior::Wipe (class name from RTTI). File name, method names, and member
 * names are inferred. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Boss/Diablon/DiablonBehaviorBase.h"
#include "Game/Boss/Diablon/DiablonExecuter.h"
#include "Game/Common/MessageManager.h"

namespace Boss {
namespace Diablon {
namespace Behavior {

class Wipe : public BehaviorBase {
  public:
    /* Values stored in m_state (names inferred from Initialize and Update; m_state stays s32 to
     * match ++m_state and four-byte word accesses in the PS2 release). */
    enum State {
        STATE_START = 0,
        STATE_WAIT_START = 1,
        STATE_ATTACK = 2,
        STATE_END = 100,
        STATE_WAIT_END = 101
    };

    explicit Wipe(const boost::shared_ptr<Diablon> &diablon);
    virtual ~Wipe();
    virtual void Initialize(s32 previousId, const InitializeArgs &args);
    virtual void Exit(s32 nextId);
    virtual void Update(float dt);

    static boost::shared_ptr<BehaviorBase> Create(const boost::shared_ptr<Diablon> &diablon);
    static void OnExecuterCreate(Executer::Impl *impl);
    static void OnExecuterDestroy(Executer::Impl *impl);

    /* 0x14 */ s32 m_state; /* a State value (102 after STATE_WAIT_END) */
};
CHECK_SIZEOF(Boss::Diablon::Behavior::Wipe, 0x18);

Wipe::Wipe(const boost::shared_ptr<Diablon> &diablon) : BehaviorBase(diablon, "Wipe", Type::Wipe) {}

Wipe::~Wipe() {}

/* Precondition: m_diablon must be non-null. */
void Wipe::Initialize(s32, const InitializeArgs &) {
    m_diablon->m_flags.Set(Diablon::FLAG_PAUSE_DESIRE_UPDATE);
    m_state = STATE_START;
}

/* Precondition: m_diablon must be non-null. */
void Wipe::Exit(s32) {
    m_diablon->m_flags.Reset(Diablon::FLAG_PAUSE_DESIRE_UPDATE);
}

/* Preconditions: m_diablon, m_diablon->m_params, and m_diablon->m_executer must be non-null;
 * Initialize() must have initialized m_state. */
void Wipe::Update(float dt) {
    switch (m_state) {
    case STATE_START: {
        m_diablon->m_executer->SendAction(Parts::Action(Parts::Action::TYPE_WIPE_START));
        MessageManager *messages = MessageManager::Instance();
        messages->EntryMessage(m_diablon->m_params->wipeMessageId, 0, 1, 0);
        ++m_state;
        break;
    }
    case STATE_WAIT_START:
        if (m_diablon->m_flags.Test(Diablon::FLAG_BODY_MOTION_END)) {
            m_diablon->m_executer->SendAction(Parts::Action(Parts::Action::TYPE_WIPE_ATTACK));
            ++m_state;
        }
        break;
    case STATE_ATTACK:
        if (m_diablon->m_flags.Test(Diablon::FLAG_BODY_MOTION_END)) {
            m_state = STATE_END;
        }
        break;
    case STATE_END:
        m_diablon->m_executer->SendAction(Parts::Action(Parts::Action::TYPE_WIPE_END));
        ++m_state;
        break;
    case STATE_WAIT_END:
        if (m_diablon->m_flags.Test(Diablon::FLAG_BODY_MOTION_END)) {
            m_diablon->m_executer->ChangeBehavior(InitializeArgs(Type::Idle));
            ++m_state;
        }
        break;
    }
}

boost::shared_ptr<BehaviorBase> Wipe::Create(const boost::shared_ptr<Diablon> &diablon) {
    return boost::shared_ptr<BehaviorBase>(new Wipe(diablon));
}

void Wipe::OnExecuterCreate(Executer::Impl *) {}
void Wipe::OnExecuterDestroy(Executer::Impl *) {}

const BehaviorDesc g_wipeBehaviorDesc = {
    Wipe::Create,
    Wipe::OnExecuterCreate,
    Wipe::OnExecuterDestroy,
};

} // namespace Behavior
} // namespace Diablon
} // namespace Boss
