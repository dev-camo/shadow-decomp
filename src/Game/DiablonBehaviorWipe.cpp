/* Boss::Diablon::Behavior::Wipe (class name from RTTI). File name, method names, and member
 * names are inferred. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/DiablonBehaviorBase.h"
#include "Game/DiablonExecuter.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/UnkManager_80109D64.h"

namespace Boss {
namespace Diablon {
namespace Behavior {

class Wipe : public BehaviorBase {
  public:
    explicit Wipe(const boost::shared_ptr<Diablon> &diablon)
        : BehaviorBase(diablon, "Wipe", Type::Wipe) {}
    virtual ~Wipe();
    virtual void Initialize(s32 previousId, const InitializeArgs &args);
    virtual void Exit(s32 nextId);
    virtual void Update(float dt);

    static boost::shared_ptr<BehaviorBase> Create(const boost::shared_ptr<Diablon> &diablon);
    static void OnExecuterCreate(Executer::Impl *impl);
    static void OnExecuterDestroy(Executer::Impl *impl);

    /* 0x14 */ s32 m_state;
};
CHECK_SIZEOF(Boss::Diablon::Behavior::Wipe, 0x18);

Wipe::~Wipe() {}

/* Precondition: m_diablon must be non-null. */
void Wipe::Initialize(s32, const InitializeArgs &) {
    m_diablon->m_flags.Set(Diablon::FLAG_PAUSE_DESIRE_UPDATE);
    m_state = 0;
}

/* Precondition: m_diablon must be non-null. */
void Wipe::Exit(s32) {
    m_diablon->m_flags.Reset(Diablon::FLAG_PAUSE_DESIRE_UPDATE);
}

/* Preconditions: m_diablon, m_diablon->m_params, and m_diablon->m_executer must be non-null;
 * Initialize() must have initialized m_state. */
void Wipe::Update(float dt) {
    switch (m_state) {
    case 0:
        m_diablon->m_executer->SendAction(Parts::Action(Parts::Action::TYPE_WIPE_START));
        UnkManager_80109D64::Instance()->EntryMessage(m_diablon->m_params->wipeMessageId, 0, 1, 0);
        ++m_state;
        break;
    case 1:
        if (m_diablon->m_flags.Test(Diablon::FLAG_BODY_MOTION_END)) {
            m_diablon->m_executer->SendAction(Parts::Action(Parts::Action::TYPE_WIPE_ATTACK));
            ++m_state;
        }
        break;
    case 2:
        if (m_diablon->m_flags.Test(Diablon::FLAG_BODY_MOTION_END)) {
            m_state = 100;
        }
        break;
    case 100:
        m_diablon->m_executer->SendAction(Parts::Action(Parts::Action::TYPE_WIPE_END));
        ++m_state;
        break;
    case 101:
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
