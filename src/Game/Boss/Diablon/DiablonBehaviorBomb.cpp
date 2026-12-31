/* Boss::Diablon::Behavior::Bomb (class name from RTTI). File name, method names, and member
 * names are inferred. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Boss/Diablon/DiablonBehaviorBase.h"
#include "Game/Boss/Diablon/DiablonExecuter.h"
#include "Game/Common/MessageManager.h"

namespace Boss {
namespace Diablon {
namespace Behavior {

class Bomb : public BehaviorBase {
  public:
    /* Values stored in m_state (names inferred from Initialize and Update; m_state stays s32 to
     * match ++m_state and four-byte word accesses in the PS2 release). */
    enum State {
        STATE_START = 0,
        STATE_WAIT_START = 1,
        STATE_GROW = 2,
        STATE_END = 100,
        STATE_FINISH = 101
    };

    explicit Bomb(const boost::shared_ptr<Diablon> &diablon);
    virtual ~Bomb();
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
CHECK_SIZEOF(Boss::Diablon::Behavior::Bomb, 0x20);

Bomb::Bomb(const boost::shared_ptr<Diablon> &diablon) : BehaviorBase(diablon, "Bomb", Type::Bomb) {}

Bomb::~Bomb() {}

/* Precondition: m_diablon must be non-null. */
void Bomb::Initialize(s32, const InitializeArgs &) {
    m_diablon->m_flags.Set(Diablon::FLAG_PAUSE_DESIRE_UPDATE);
    m_active = false;
    m_state = STATE_START;
}

/* Preconditions: m_diablon must be non-null; Initialize() must have initialized m_active. */
void Bomb::Exit(s32) {
    m_diablon->m_flags.Reset(Diablon::FLAG_PAUSE_DESIRE_UPDATE);
    if (m_active && m_diablon->m_executer) {
        Parts::Action action(Parts::Action::TYPE_BOMB_END);
        m_diablon->m_executer->SendAction(action);
    }
}

/* Preconditions: m_diablon, m_diablon->m_params, and m_diablon->m_executer must be non-null;
 * Initialize() must have initialized m_active and m_state (STATE_GROW also requires m_timer
 * initialized by STATE_WAIT_START). */
void Bomb::Update(float dt) {
    switch (m_state) {
    case STATE_START: {
        m_diablon->m_executer->SendAction(Parts::Action(Parts::Action::TYPE_BOMB_START));
        m_active = true;
        MessageManager *messages = MessageManager::Instance();
        messages->EntryMessage(m_diablon->m_params->bombMessageId, 0, 1, 0);
        ++m_state;
        break;
    }
    case STATE_WAIT_START:
        if (m_diablon->m_flags.Test(Diablon::FLAG_BODY_MOTION_END)) {
            m_diablon->m_executer->SendAction(Parts::Action(Parts::Action::TYPE_BOMB_EXPLODE));
            m_diablon->m_executer->SendAction(
                Parts::Action(Parts::Action::TYPE_CONSUME_BOMB_CHARGE));
            m_timer = 0.0f;
            ++m_state;
        }
        break;
    case STATE_GROW:
        m_timer += dt;
        if (m_timer >= m_diablon->m_params->bombGrowDuration &&
            m_diablon->m_flags.Test(Diablon::FLAG_BODY_MOTION_END)) {
            m_state = STATE_END;
        }
        break;
    case STATE_END:
        m_diablon->m_executer->SendAction(Parts::Action(Parts::Action::TYPE_BOMB_END));
        m_active = false;
        ++m_state;
        break;
    case STATE_FINISH:
        m_diablon->m_executer->ChangeBehavior(InitializeArgs(Type::Idle));
        ++m_state;
        break;
    }
}

boost::shared_ptr<BehaviorBase> Bomb::Create(const boost::shared_ptr<Diablon> &diablon) {
    return boost::shared_ptr<BehaviorBase>(new Bomb(diablon));
}

void Bomb::OnExecuterCreate(Executer::Impl *) {}
void Bomb::OnExecuterDestroy(Executer::Impl *) {}

const BehaviorDesc g_bombBehaviorDesc = {
    Bomb::Create,
    Bomb::OnExecuterCreate,
    Bomb::OnExecuterDestroy,
};

} // namespace Behavior
} // namespace Diablon
} // namespace Boss
