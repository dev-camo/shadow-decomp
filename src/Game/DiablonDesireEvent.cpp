/* Boss::Diablon::Desire::Event (class name from RTTI). File name, method names, and member
 * names are inferred. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/DiablonBehaviorBase.h"
#include "Game/DiablonExecuter.h"
#include "Game/DiablonDesireBase.h"

namespace Boss {
namespace Diablon {
namespace Desire {

class Event : public DiablonDesireBase {
  public:
    explicit Event(const boost::shared_ptr<Diablon> &diablon)
        : DiablonDesireBase(diablon, "Event", 4), m_state(0) {
        m_flags.Set(FLAG_FORCE_UPDATE);
        m_flags.Set(FLAG_FORCE_SELECT);
    }
    virtual ~Event();
    virtual void Update(float dt);
    virtual void OnSelect();

    /* 0x1C */ s32 m_state;
};
CHECK_SIZEOF(Boss::Diablon::Desire::Event, 0x20);

Event::~Event() {}

/* Preconditions: m_diablon, m_diablon->m_executer, and m_diablon->m_params (with nonzero maxHp,
 * read by Diablon::GetHpRatio) must be non-null. */
void Event::Update(float dt) {
    (void)dt;
    switch (m_state) {
    case 0:
        m_value += 1.0f;
        break;
    case 1:
        if (m_diablon->m_executer->GetBehaviorId() != Behavior::Type::Event) {
            m_state = 100;
        }
        break;
    case 100:
        if (m_diablon->GetHpRatio() <= 0.8f) {
            m_value += 1.0f;
        }
        break;
    case 101:
        if (m_diablon->m_executer->GetBehaviorId() != Behavior::Type::Event) {
            m_state = 200;
        }
        break;
    case 200:
        if (m_diablon->m_hp <= 0) {
            m_value += 1.0f;
        }
        break;
    case 201:
        if (m_diablon->m_executer->GetBehaviorId() != Behavior::Type::Event) {
            m_state = 300;
        }
        break;
    case 300:
        break;
    }
}

/* Preconditions: m_diablon and m_diablon->m_executer must be non-null. */
void Event::OnSelect() {
    DiablonDesireBase::OnSelect();
    switch (m_state) {
    case 0:
        m_diablon->m_executer->ChangeBehavior(Behavior::InitializeArgsEvent(Behavior::EVENT_INTRO));
        ++m_state;
        break;
    case 100:
        m_diablon->m_executer->ChangeBehavior(
            Behavior::InitializeArgsEvent(Behavior::EVENT_TO_UNDER));
        ++m_state;
        break;
    case 200:
        m_diablon->m_executer->ChangeBehavior(
            Behavior::InitializeArgsEvent(Behavior::EVENT_DEFEAT));
        ++m_state;
        break;
    }
    m_value = 0.0f;
}

boost::shared_ptr<DiablonDesireBase> CreateEvent(const boost::shared_ptr<Diablon> &diablon) {
    return boost::shared_ptr<DiablonDesireBase>(new Event(diablon));
}

} // namespace Desire
} // namespace Diablon
} // namespace Boss
