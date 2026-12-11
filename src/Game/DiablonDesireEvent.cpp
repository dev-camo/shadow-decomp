/* Boss::Diablon::Desire::Event (class name from RTTI). File name, method names, and member
 * names are inferred. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/DiablonBehaviorBase.h"
#include "Game/DiablonDesireBase.h"

namespace Boss {
namespace Diablon {
namespace Desire {

class Event : public DiablonDesireBase {
  public:
    explicit Event(const boost::shared_ptr<Diablon> &diablon)
        : DiablonDesireBase(diablon, "Event", 4), m_state(0) {
        field_0x4.Set(2);
        field_0x4.Set(3);
    }
    virtual ~Event();
    virtual void Update(float dt);
    virtual void OnSelect();

    /* 0x1C */ s32 m_state;
};
CHECK_SIZEOF(Boss::Diablon::Desire::Event, 0x20);

Event::~Event() {}

/* Preconditions: m_diablon, m_diablon->field_0x68, and m_diablon->m_params (with nonzero word
 * 0x00, read by fn_802D96FC) must be non-null. */
void Event::Update(float dt) {
    (void)dt;
    switch (m_state) {
    case 0:
        m_value += 1.0f;
        break;
    case 1:
        if (fn_802D9E78(m_diablon->field_0x68) != 6) {
            m_state = 100;
        }
        break;
    case 100:
        if (fn_802D96FC(m_diablon.get()) <= 0.8f) {
            m_value += 1.0f;
        }
        break;
    case 101:
        if (fn_802D9E78(m_diablon->field_0x68) != 6) {
            m_state = 200;
        }
        break;
    case 200:
        if (m_diablon->field_0xCC <= 0) {
            m_value += 1.0f;
        }
        break;
    case 201:
        if (fn_802D9E78(m_diablon->field_0x68) != 6) {
            m_state = 300;
        }
        break;
    case 300:
        break;
    }
}

/* Preconditions: m_diablon and m_diablon->field_0x68 must be non-null. */
void Event::OnSelect() {
    DiablonDesireBase::OnSelect();
    switch (m_state) {
    case 0:
        fn_802D9ED8(m_diablon->field_0x68, Behavior::InitializeArgsEvent(0));
        ++m_state;
        break;
    case 100:
        fn_802D9ED8(m_diablon->field_0x68, Behavior::InitializeArgsEvent(1));
        ++m_state;
        break;
    case 200:
        fn_802D9ED8(m_diablon->field_0x68, Behavior::InitializeArgsEvent(2));
        ++m_state;
        break;
    }
    m_value = 0.0f;
}

} // namespace Desire
} // namespace Diablon
} // namespace Boss

extern "C" boost::shared_ptr<Boss::Diablon::Desire::DiablonDesireBase>
fn_802E7E5C(const boost::shared_ptr<Boss::Diablon::Diablon> &diablon) {
    return boost::shared_ptr<Boss::Diablon::Desire::DiablonDesireBase>(
        new Boss::Diablon::Desire::Event(diablon));
}
