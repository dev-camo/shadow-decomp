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
    explicit Wipe(const boost::shared_ptr<Diablon> &diablon) : BehaviorBase(diablon, "Wipe", 5) {}
    virtual ~Wipe();
    virtual void Initialize(s32 previousId, const InitializeArgs &args);
    virtual void Exit(s32 nextId);
    virtual void Update(float dt);

    /* 0x14 */ s32 m_state;
};
CHECK_SIZEOF(Boss::Diablon::Behavior::Wipe, 0x18);

Wipe::~Wipe() {}

/* Precondition: m_diablon must be non-null. */
void Wipe::Initialize(s32, const InitializeArgs &) {
    m_diablon->field_0x88.Set(7);
    m_state = 0;
}

/* Precondition: m_diablon must be non-null. */
void Wipe::Exit(s32) {
    m_diablon->field_0x88.Reset(7);
}

/* Preconditions: m_diablon, m_diablon->m_params, and m_diablon->m_executer must be non-null;
 * Initialize() must have initialized m_state. */
void Wipe::Update(float dt) {
    switch (m_state) {
    case 0:
        m_diablon->m_executer->SendAction(Parts::Action(2));
        UnkManager_80109D64::Instance()->EntryMessage(m_diablon->m_params->field_0xAC, 0, 1, 0);
        ++m_state;
        break;
    case 1:
        if (m_diablon->field_0x88.Test(4)) {
            m_diablon->m_executer->SendAction(Parts::Action(3));
            ++m_state;
        }
        break;
    case 2:
        if (m_diablon->field_0x88.Test(4)) {
            m_state = 100;
        }
        break;
    case 100:
        m_diablon->m_executer->SendAction(Parts::Action(4));
        ++m_state;
        break;
    case 101:
        if (m_diablon->field_0x88.Test(4)) {
            m_diablon->m_executer->ChangeBehavior(InitializeArgs(1));
            ++m_state;
        }
        break;
    }
}

} // namespace Behavior
} // namespace Diablon
} // namespace Boss

extern "C" boost::shared_ptr<Boss::Diablon::Behavior::BehaviorBase>
fn_802E6E6C(const boost::shared_ptr<Boss::Diablon::Diablon> &diablon) {
    return boost::shared_ptr<Boss::Diablon::Behavior::BehaviorBase>(
        new Boss::Diablon::Behavior::Wipe(diablon));
}

extern "C" void fn_802E6E68(Boss::Diablon::Executer::Impl *) {}
extern "C" void fn_802E6E64(Boss::Diablon::Executer::Impl *) {}

const UnkDiablonBehaviorDesc_80501798 lbl_80507268 = {
    fn_802E6E6C,
    fn_802E6E68,
    fn_802E6E64,
};
