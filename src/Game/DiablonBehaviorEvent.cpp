/* Boss::Diablon::Behavior::Event (class name from RTTI): the Diablon behaviour that places the
 * boss and the characters for one of three scripted events and plays the event's camera motion.
 * File name, method names and member names are inferred. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/DiablonBehaviorBase.h"
#include "Game/AngleConversion.h"
#include "Game/CameraModeUser.h"
#include "Game/CharCommand.h"
/* Matching workaround: included for its never-called CastToCharaColliBaseCharInfo, which stands in
 * for the original's unknown inline function: the unit's .data starts with the 0xC-byte RTTI base
 * list naming CharaColliBase (0x805584C8), as in the files listed in that header. Revisit with the
 * original inline function. */
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/CsdOneShot.h"
#include "Game/ExternalCameraRequest.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkManager_80074470.h"
#include "Game/fn_80169BB0.h"
#include "Game/UnkResource_80012700.h"
#include "Game/fn_800B8000.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/UnkManager_80109D64.h"
#include "boost/bind.hpp"
#include <dolphin/mtx.h>

namespace Boss {
namespace Diablon {

/* Boss::Diablon::ToUnderCommand (class name from RTTI, with CharCommand as its only base): the
 * command (id 0x501) that event 1 sends to the character at Diablon's 0x78. Its vtable
 * (0x805585E0) replaces only the destructor. Both members are inline, which places the vtable
 * and its RTTI after those of boost::bad_weak_ptr in .data and .sdata, as in the original. */
class ToUnderCommand : public CharCommand {
  public:
    ToUnderCommand() : CharCommand(0x501, 4) {}
    virtual ~ToUnderCommand() {}
};
CHECK_SIZEOF(Boss::Diablon::ToUnderCommand, 0x14);

namespace Behavior {

/* Boss::Diablon::Behavior::Event (class name from RTTI, with BehaviorBase as its only base). The
 * factory (0x802D377C) allocates 0x40 bytes; the vtable is at 0x80558594. */
class Event : public BehaviorBase {
  public:
    explicit Event(const boost::shared_ptr<Diablon> &diablon);
    virtual ~Event();
    virtual void Enter(s32 previousId, const InitializeArgs &args);
    virtual void Exit(s32 nextId);
    virtual void Update(float dt);

    /* Places the boss and the two characters as the current event's entry gives (name
     * inferred from the body). */
    void fn_802D3934();
    /* Applies the camera motion at m_time to m_cameraMode, placed by a matrix built from the
     * boss's position and yaw (does nothing while m_motion is null). */
    void fn_802D3ADC();
    void OnSwitch(SonicteamUSA::System::Camera::CameraModeUser::SwitchEventArgs &args);
    void OnUpdate(SonicteamUSA::System::Camera::CameraModeUser::UpdateEventArgs &args);
    /* Loads the event's camera motion, creates m_cameraMode with both callbacks and requests the
     * external camera; does nothing when the event has no motion. */
    void fn_802D41A0();
    /* The messages at the end of event 1 and the end signal of event 2. */
    void fn_802D466C();
    /* The start of each event: event 0 shows the CSD file and its message, event 1 sends
     * ToUnderCommand to the character at Diablon's 0x78 and event 2 plays its messages, starts
     * the parts' action 12 and creates the object of fn_8034DF48(7, -2). */
    void fn_802D4768();
    /* True while the character at Diablon's 0x78 still exists. */
    bool fn_802D49D0();

    /* 0x14 */ boost::weak_ptr<PJSCamera::ExternalCameraRequest> m_request;
    /* 0x1C */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraModeUser> m_cameraMode;
    /* 0x24 */ UnkCameraMotion_80012510 *m_motion;
    /* 0x28 */ float m_time;
    /* 0x2C */ float m_speed;
    /* Bit 0 is set while the demo runs (Exit then calls fn_80175EEC with 3); bit 1 once event 2
     * has sent its end signal (fn_80175EEC with 6). */
    /* 0x30 */ UnkBitFlags_80014E04 m_flags;
    /* The index into s_events, from Enter's InitializeArgsEvent. */
    /* 0x34 */ s32 m_eventId;
    /* The delay before the event starts. */
    /* 0x38 */ float m_timer;
    /* 0x3C */ s32 m_state;
};
CHECK_SIZEOF(Boss::Diablon::Behavior::Event, 0x40);

namespace {

/* One event's setup (member names inferred). */
struct EventDesc {
    /* The delay before the event starts. */
    float m_delay;
    /* The boss's position. */
    Vec m_position;
    /* Where the character at Diablon's 0x78 is placed, turned by 180 degrees. */
    Vec m_characterPosition;
    /* Where m_target's character is placed. */
    Vec m_targetPosition;
    /* The parts' action when the event starts. */
    s32 m_action;
    /* The camera motion (negative: none). */
    s32 m_motion;
    /* The behaviour that follows the event (0: none). */
    s32 m_nextBehavior;
};

/* The three events (USA (GUPE8P) 0x805584D4).
 * Matching workaround: a non-const table of SDK Vec members stands in for the original's form,
 * which is not known. In the original the delays and the ids are static data and the static
 * initialiser 0x802D513C stores all 27 vector components, one lfs/stfs pair each, into a table
 * whose vectors are zero in .data. This compiler stores a member of a statically initialised
 * table at run time only when its initialiser is not a constant. A struct with a member that
 * has a constructor (such as Fn8040Vector3) gets an implicit constructor, and the compiler
 * rejects brace initialisation of such a struct. No form found here gives those stores. The
 * original table is probably const: with the table declared const, fn_802D3934 loads the
 * components before its stores through m_diablon as the original does (measured), and a const
 * table with run-time members stays in .data. Declared const here, the fully static table moves
 * to .rodata and fn_802D41A0, Enter and Update address it differently.
 * Residual, in all three regions: the static initialiser (0x90 bytes) and its .ctors entry are
 * missing; .data holds the 12 nonzero vector words that the initialiser stores; .sdata2 lacks the
 * initialiser's constants 5, 260, -50 and 50 (0x14 bytes with padding). In fn_802D3934 the
 * original loads the x and y of the entry's position before storing x into the boss's position,
 * where this build loads each component just before its store: 5 words differ among the 81 of
 * its 104 words that carry no relocation (positions 17 to 21). Revisit when the original vector
 * type or initialiser form is found. */
EventDesc s_events[3] = {
    {0.0f, {0.0f, 0.0f, 0.0f}, {0.0f, 5.0f, 60.0f}, {0.0f, 5.0f, 260.0f}, 15, 15, 1},
    {0.5f, {0.0f, 0.0f, 0.0f}, {-50.0f, 5.0f, 0.0f}, {0.0f, 5.0f, 260.0f}, 16, 13, 1},
    {1.0f, {0.0f, 0.0f, 0.0f}, {50.0f, 5.0f, 0.0f}, {0.0f, 5.0f, 260.0f}, 17, 14, 0},
};

} // namespace

} // namespace Behavior

namespace Behavior {

Event::Event(const boost::shared_ptr<Diablon> &diablon) : BehaviorBase(diablon, "Event", 6) {
    m_motion = 0;
}

Event::~Event() {}

/* Preconditions: m_diablon must be non-null; args must be an InitializeArgsEvent whose event id
 * is 0, 1 or 2. */
void Event::Enter(s32, const InitializeArgs &args) {
    m_diablon->field_0x88.Set(7);
    m_diablon->field_0x88.Set(8);
    m_eventId = static_cast<const InitializeArgsEvent &>(args).m_eventId;
    m_flags.Clear();
    fn_802D4768();
    m_timer = s_events[m_eventId].m_delay;
    m_state = 0;
}

/* Preconditions: m_diablon must be non-null; Enter() must have initialised m_flags. */
void Event::Exit(s32) {
    m_diablon->field_0x88.Clear(7);
    m_diablon->field_0x88.Clear(8);
    fn_801CEAD4(m_request);
    if (m_flags.Test(0)) {
        UnkManager_80074470::Instance()->fn_80175EEC(3, false);
    }
}

/* Preconditions: m_diablon and m_diablon->field_0x68 must be non-null; Enter() must have
 * initialised m_eventId, m_timer and m_state. */
void Event::Update(float dt) {
    switch (m_state) {
    case 0:
        if (fn_802D49D0()) {
            m_state++;
        }
        break;
    case 1:
        m_timer -= dt;
        if (m_timer <= 0.0f) {
            UnkManager_80074470::Instance()->fn_80175EEC(4, false);
            m_flags.Set(0);
            fn_802D3934();
            fn_802D9E4C(m_diablon->field_0x68, Parts::Action(s_events[m_eventId].m_action));
            fn_802D41A0();
            m_state++;
        }
        break;
    case 2:
        m_speed = 60.0f * dt;
        if (m_motion != 0 && !m_flags.Test(1) && m_eventId == 2 &&
            m_time >= m_motion->field_0x8 - 60.0f) {
            m_flags.Set(1);
            UnkManager_80074470::Instance()->fn_80175EEC(6, false);
        }
        if (m_motion == 0 || fn_80011B7C(m_motion, &m_time, &m_speed) != 0) {
            fn_802D466C();
            if (s_events[m_eventId].m_nextBehavior != 0) {
                fn_802D9ED8(m_diablon->field_0x68,
                            InitializeArgs(s_events[m_eventId].m_nextBehavior));
            }
        }
        break;
    }
}

bool Event::fn_802D49D0() {
    return !m_diablon->field_0x78.expired();
}

} // namespace Behavior

namespace Behavior {

/* Preconditions: m_diablon and m_diablon->m_params must be non-null (event 2 also requires
 * m_diablon->field_0x68). */
void Event::fn_802D4768() {
    UnkManager_80109D64 *manager = UnkManager_80109D64::Instance();
    switch (m_eventId) {
    case 0:
        fn_8035367C("CSDFiles/BChara_SandD", "bchara", "open");
        fn_801FAF00(manager, m_diablon->m_params->field_0x90, 0, 0, 0);
        break;
    case 1: {
        m_diablon->field_0x88.Set(0);
        boost::shared_ptr<CharInfo> character = m_diablon->field_0x78.lock();
        if (character.get() != 0) {
            character->fn_801DC980(new ToUnderCommand());
        }
        break;
    }
    case 2:
        if (m_flags.Test(0)) {
            fn_801FAAA4(manager);
        }
        fn_801FAF00(manager, m_diablon->m_params->field_0xA4, 0, 1, 0);
        fn_801FAF00(manager, m_diablon->m_params->field_0xA8, 0, 0, 0);
        if (m_flags.Test(0)) {
            fn_801FAAB4(manager);
        }
        fn_802D9E4C(m_diablon->field_0x68, Parts::Action(12));
        fn_8034DF48(7, -2);
        break;
    }
}

/* Preconditions: m_diablon and m_diablon->m_params must be non-null. */
void Event::fn_802D466C() {
    UnkManager_80109D64 *manager = UnkManager_80109D64::Instance();
    switch (m_eventId) {
    case 0:
        /* Event 0 does nothing here. The case is listed: without it the compiler compares
         * against 2 first, where the original compares against 1 first as Update does. */
        break;
    case 1:
        if (m_flags.Test(0)) {
            fn_801FAAA4(manager);
        }
        fn_801FAF00(manager, m_diablon->m_params->field_0x9C, 0, 1, 0);
        fn_801FAF00(manager, m_diablon->m_params->field_0xA0, 0, 0, 0);
        if (m_flags.Test(0)) {
            fn_801FAAB4(manager);
        }
        break;
    case 2:
        if (!m_flags.Test(1)) {
            m_flags.Set(1);
            UnkManager_80074470::Instance()->fn_80175EEC(6, false);
        }
        break;
    }
}

/* Preconditions: m_diablon must be non-null. The callbacks bind this: the owner of m_cameraMode
 * must not call them after the behaviour is destroyed (the destructor only releases
 * m_cameraMode). */
void Event::fn_802D41A0() {
    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    int key = m_diablon->field_0x84;
    int motion = s_events[m_eventId].m_motion;
    if (motion < 0) {
        return;
    }
    m_motion = static_cast<UnkCameraMotion_80012510 *>(resources->GetChunk(key, motion));
    m_cameraMode = fn_80009704(0, 0);
    if (m_cameraMode.get() != 0) {
        m_cameraMode->field_0xAC = CameraSwitchCallback(boost::bind(&Event::OnSwitch, this, _1));
        m_cameraMode->m_callback = CameraUpdateCallback(boost::bind(&Event::OnUpdate, this, _1));
    }
    if (m_motion != 0) {
        m_time = m_motion->field_0x4;
    }
    m_request = fn_801CED24(m_cameraMode, 0, 0, 0, 0, 0, 1);
}

void Event::OnSwitch(SonicteamUSA::System::Camera::CameraModeUser::SwitchEventArgs &) {
    fn_802D3ADC();
}

void Event::OnUpdate(SonicteamUSA::System::Camera::CameraModeUser::UpdateEventArgs &) {
    fn_802D3ADC();
}

void Event::fn_802D3ADC() {
    if (m_motion != 0) {
        Fn8040Matrix34 matrix = fn_8040B034(m_diablon->m_position);
        fn_8040B848(&matrix, m_diablon->m_rotation.y);
        fn_8000FBFC(m_cameraMode, m_motion, &matrix, m_time);
    }
}

/* Preconditions: m_diablon must be non-null; m_eventId must be 0, 1 or 2. */
void Event::fn_802D3934() {
    const EventDesc &event = s_events[m_eventId];
    m_diablon->m_position.x = event.m_position.x;
    m_diablon->m_position.y = event.m_position.y;
    m_diablon->m_position.z = event.m_position.z;
    m_diablon->m_rotation = UnkRotation3(fn_8000AB90(0.0f), fn_8000AB90(180.0f), fn_8000AB90(0.0f));

    boost::weak_ptr<CharInfo> character(m_diablon->field_0x78);
    if (!character.expired()) {
        fn_800B8000(
            character,
            Fn8040Vector3(event.m_characterPosition.x, event.m_characterPosition.y,
                          event.m_characterPosition.z),
            UnkRotation3(DegreesToRadians(0.0f), DegreesToRadians(180.0f), DegreesToRadians(0.0f)));
    }
    boost::weak_ptr<CharInfo> target(m_diablon->m_target);
    if (!target.expired()) {
        fn_800B8000(target,
                    Fn8040Vector3(event.m_targetPosition.x, event.m_targetPosition.y,
                                  event.m_targetPosition.z),
                    lbl_805E07B8);
    }
}

} // namespace Behavior
} // namespace Diablon
} // namespace Boss

extern "C" boost::shared_ptr<Boss::Diablon::Behavior::BehaviorBase>
fn_802D377C(const boost::shared_ptr<Boss::Diablon::Diablon> &diablon) {
    return boost::shared_ptr<Boss::Diablon::Behavior::BehaviorBase>(
        new Boss::Diablon::Behavior::Event(diablon));
}

extern "C" void fn_802D3778(Boss::Diablon::UnkExecuterState_802DA530 *) {}
extern "C" void fn_802D3774(Boss::Diablon::UnkExecuterState_802DA530 *) {}

const UnkDiablonBehaviorDesc_80501798 lbl_805015B4 = {
    fn_802D377C,
    fn_802D3778,
    fn_802D3774,
};
