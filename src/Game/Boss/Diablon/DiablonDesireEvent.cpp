/* Boss::Diablon::Desire::Event (class name from RTTI). File name, method names, and member
 * names are inferred. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Boss/Diablon/DiablonBehaviorBase.h"
#include "Game/Boss/Diablon/DiablonExecuter.h"
#include "Game/Boss/Diablon/DiablonDesireBase.h"

namespace Boss {
namespace Diablon {
namespace Desire {

class Event : public DiablonDesireBase {
  public:
    /* Desire progression states stored in m_state (names inferred from Update and OnSelect;
     * m_state stays s32 because the PS2 release SLUS-21261 accesses it as a four-byte word at
     * 0x5E1C44-0x5E1D84 and 0x5E1E34-0x5E1F5C, and OnSelect advances states with ++m_state). */
    enum State {
        STATE_WAIT_INTRO = 0,
        STATE_PLAYING_INTRO = 1,
        STATE_WAIT_TO_UNDER = 100,
        STATE_PLAYING_TO_UNDER = 101,
        STATE_WAIT_DEFEAT = 200,
        STATE_PLAYING_DEFEAT = 201,
        STATE_DONE = 300
    };

    explicit Event(const boost::shared_ptr<Diablon> &diablon);
    virtual ~Event();
    virtual void Update(float dt);
    virtual void OnSelect();

    /* Current event desire state (State; see Update and OnSelect). */
    /* 0x1C */ s32 m_state;
};
CHECK_SIZEOF(Boss::Diablon::Desire::Event, 0x20);

Event::Event(const boost::shared_ptr<Diablon> &diablon)
    : DiablonDesireBase(diablon, "Event", 4), m_state(STATE_WAIT_INTRO) {
    m_flags.Set(FLAG_FORCE_UPDATE);
    m_flags.Set(FLAG_FORCE_SELECT);
}

Event::~Event() {}

/* Preconditions: m_diablon, m_diablon->m_executer, and m_diablon->m_params (with nonzero maxHp,
 * read by Diablon::GetHpRatio) must be non-null. */
void Event::Update(float dt) {
    (void)dt;
    switch (m_state) {
    case STATE_WAIT_INTRO:
        m_value += 1.0f;
        break;
    case STATE_PLAYING_INTRO:
        if (m_diablon->m_executer->GetBehaviorId() != Behavior::Type::Event) {
            m_state = STATE_WAIT_TO_UNDER;
        }
        break;
    case STATE_WAIT_TO_UNDER:
        if (m_diablon->GetHpRatio() <= 0.8f) {
            m_value += 1.0f;
        }
        break;
    case STATE_PLAYING_TO_UNDER:
        if (m_diablon->m_executer->GetBehaviorId() != Behavior::Type::Event) {
            m_state = STATE_WAIT_DEFEAT;
        }
        break;
    case STATE_WAIT_DEFEAT:
        if (m_diablon->m_hp <= 0) {
            m_value += 1.0f;
        }
        break;
    case STATE_PLAYING_DEFEAT:
        if (m_diablon->m_executer->GetBehaviorId() != Behavior::Type::Event) {
            m_state = STATE_DONE;
        }
        break;
    case STATE_DONE:
        break;
    }
}

/* Preconditions: m_diablon and m_diablon->m_executer must be non-null. */
void Event::OnSelect() {
    DiablonDesireBase::OnSelect();
    switch (m_state) {
    case STATE_WAIT_INTRO:
        m_diablon->m_executer->ChangeBehavior(Behavior::InitializeArgsEvent(Behavior::EVENT_INTRO));
        ++m_state;
        break;
    case STATE_WAIT_TO_UNDER:
        m_diablon->m_executer->ChangeBehavior(
            Behavior::InitializeArgsEvent(Behavior::EVENT_TO_UNDER));
        ++m_state;
        break;
    case STATE_WAIT_DEFEAT:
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
