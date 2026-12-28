/* Boss::Diablon::Behavior::Event (class name from RTTI): the Diablon behaviour that places the
 * boss and the characters for one of three scripted events and plays the event's camera motion.
 * File name, method names and member names are inferred. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/DiablonBehaviorBase.h"
#include "Game/DiablonExecuter.h"
#include "Game/AngleConversion.h"
#include "Game/CameraModeUser.h"
#include "Game/KeyFrameCamera.h"
#include "Game/CharCommand.h"
/* Matching workaround: included for its never-called CastToCharaColliBaseCharInfo, which stands in
 * for the original's unknown inline function: the unit's .data starts with the 0xC-byte RTTI base
 * list naming CharaColliBase (0x805584C8), as in the files listed in that header. Revisit with the
 * original inline function. */
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/CsdOneShot.h"
#include "Game/ExternalCameraRequest.h"
#include "Game/CameraRequest.h"
#include "Game/PJSCameraIds.h"
#include "Game/KeyFrameMotion.h"
#include "Game/MetersToUnits.h"
#include "Game/BitSet.h"
#include "Game/StageActionManager.h"
#include "Game/fn_80169BB0.h"
#include "Game/ResourceManager.h"
#include "Game/PlayerUtility.h"
#include "Game/Geometry.h"
#include "Game/MessageManager.h"
#include "boost/bind.hpp"
#include <dolphin/mtx.h>

using PJSCamera::CreateExternalCameraRequest;
using PJSCamera::ReleaseExternalCameraRequest;
using SonicteamUSA::System::Camera::CameraRequest;

namespace Boss {
namespace Diablon {

/* Boss::Diablon::ToUnderCommand (class name from RTTI, with CharCommand as its only base): the
 * command (id 0x501) that EVENT_TO_UNDER sends to m_diablon->m_partner. Its vtable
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
    /* Bit indices in m_flags (names inferred from Exit, Update, StartEvent, and EndEvent). */
    enum Flag {
        /* Set when Update starts the event and requests StageAction::Event; only Initialize clears
         * it. Exit then requests StageAction::Play, and EndEvent sends the messages of
         * EVENT_TO_UNDER between MessageManager::Enable and Disable. StartEvent tests it as well,
         * but Initialize clears the flags just before it calls StartEvent, so it is never set
         * there. */
        FLAG_DEMO_ACTIVE = 0,
        /* Set once EVENT_DEFEAT has requested StageAction::Goal. */
        FLAG_GOAL_REQUESTED = 1
    };

    /* Values stored in m_state (names inferred from Initialize and Update; m_state stays s32 to
     * match m_state++ and four-byte word accesses in the PS2 release). */
    enum State { STATE_WAIT_PARTNER = 0, STATE_DELAY = 1, STATE_PLAYING = 2 };

    explicit Event(const boost::shared_ptr<Diablon> &diablon);
    virtual ~Event();
    virtual void Initialize(s32 previousId, const InitializeArgs &args);
    virtual void Exit(s32 nextId);
    virtual void Update(float dt);

    static boost::shared_ptr<BehaviorBase> Create(const boost::shared_ptr<Diablon> &diablon);
    static void OnExecuterCreate(Executer::Impl *impl);
    static void OnExecuterDestroy(Executer::Impl *impl);

    /* Places the boss and the two characters as the current event's entry gives (name
     * inferred from the body). */
    void PlaceCharacters();
    /* Applies the camera motion at m_frame to m_cameraMode, placed by a matrix built from the
     * boss's position and yaw (does nothing while m_motion is null). */
    void UpdateCamera();
    void OnSwitchOn(SonicteamUSA::System::Camera::CameraModeUser::SwitchEventArgs &args);
    void OnUpdate(SonicteamUSA::System::Camera::CameraModeUser::UpdateEventArgs &args);
    /* Loads the event's camera motion, creates m_cameraMode with both callbacks and requests the
     * external camera; does nothing when the event has no motion. */
    void StartCamera();
    /* The messages at the end of EVENT_TO_UNDER and the end signal of EVENT_DEFEAT. */
    void EndEvent();
    /* The start of each event: EVENT_INTRO shows the CSD file and its message, EVENT_TO_UNDER
     * sends ToUnderCommand to m_diablon->m_partner and EVENT_DEFEAT plays its messages, sends the
     * parts TYPE_DEFEAT_START and creates the object of fn_8034DF48(7, -2). */
    void StartEvent();
    /* True while m_diablon->m_partner still exists. */
    bool HasPartner();

    /* 0x14 */ boost::weak_ptr<PJSCamera::ExternalCameraRequest> m_request;
    /* 0x1C */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraModeUser> m_cameraMode;
    /* 0x24 */ KeyFrameMotion *m_motion;
    /* 0x28 */ float m_frame;
    /* 0x2C */ float m_speed;
    /* Flag bits. */
    /* 0x30 */ BitSet32 m_flags;
    /* The index into s_events, from Initialize's InitializeArgsEvent. */
    /* 0x34 */ EventId m_eventId;
    /* The delay before the event starts. */
    /* 0x38 */ float m_timer;
    /* Current event phase (a State value). */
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
    /* Where m_diablon->m_partner is placed, turned by 180 degrees. */
    Vec m_characterPosition;
    /* Where m_target's character is placed. */
    Vec m_targetPosition;
    /* The parts' action when the event starts. */
    Parts::Action::Type m_action;
    /* The camera motion (negative: none). */
    s32 m_motion;
    /* The behaviour that follows the event (Type::None: none). */
    s32 m_nextBehavior;
};

/* The three events. The static initialiser (USA (GUPE8P) 0x802D513C) stores each component of their
 * positions, the zeros included, while the delays and the ids are static data. So the components
 * were converted; that they were in metres is inferred from the round numbers. That the table is
 * const shows in PlaceCharacters, which loads two components of a position before it stores the
 * first. */
const EventDesc s_events[3] = {
    {0.0f,
     {MetersToUnits(0.0f), MetersToUnits(0.0f), MetersToUnits(0.0f)},
     {MetersToUnits(0.0f), MetersToUnits(0.5f), MetersToUnits(6.0f)},
     {MetersToUnits(0.0f), MetersToUnits(0.5f), MetersToUnits(26.0f)},
     Parts::Action::TYPE_EVENT_INTRO,
     15,
     Type::Idle},
    {0.5f,
     {MetersToUnits(0.0f), MetersToUnits(0.0f), MetersToUnits(0.0f)},
     {MetersToUnits(-5.0f), MetersToUnits(0.5f), MetersToUnits(0.0f)},
     {MetersToUnits(0.0f), MetersToUnits(0.5f), MetersToUnits(26.0f)},
     Parts::Action::TYPE_EVENT_TO_UNDER,
     13,
     Type::Idle},
    {1.0f,
     {MetersToUnits(0.0f), MetersToUnits(0.0f), MetersToUnits(0.0f)},
     {MetersToUnits(5.0f), MetersToUnits(0.5f), MetersToUnits(0.0f)},
     {MetersToUnits(0.0f), MetersToUnits(0.5f), MetersToUnits(26.0f)},
     Parts::Action::TYPE_EVENT_DEFEAT,
     14,
     Type::None},
};

} // namespace

Event::Event(const boost::shared_ptr<Diablon> &diablon)
    : BehaviorBase(diablon, "Event", Type::Event) {
    m_motion = 0;
}

Event::~Event() {}

/* Preconditions: m_diablon must be non-null; args must be an InitializeArgsEvent whose event id
 * is 0, 1 or 2. */
void Event::Initialize(s32, const InitializeArgs &args) {
    m_diablon->m_flags.Set(Diablon::FLAG_PAUSE_DESIRE_UPDATE);
    m_diablon->m_flags.Set(Diablon::FLAG_PAUSE_DESIRE_SELECT);
    m_eventId = static_cast<const InitializeArgsEvent &>(args).m_eventId;
    m_flags.Clear();
    StartEvent();
    m_timer = s_events[m_eventId].m_delay;
    m_state = STATE_WAIT_PARTNER;
}

/* Preconditions: m_diablon must be non-null; Initialize() must have initialised m_flags. */
void Event::Exit(s32) {
    m_diablon->m_flags.Reset(Diablon::FLAG_PAUSE_DESIRE_UPDATE);
    m_diablon->m_flags.Reset(Diablon::FLAG_PAUSE_DESIRE_SELECT);
    ReleaseExternalCameraRequest(m_request);
    if (m_flags.Test(FLAG_DEMO_ACTIVE)) {
        StageActionManager::Instance()->ChangeEntry(StageAction::Play, false);
    }
}

/* Preconditions: m_diablon and m_diablon->m_executer must be non-null; Initialize() must have
 * initialised m_eventId, m_timer and m_state. */
void Event::Update(float dt) {
    switch (m_state) {
    case STATE_WAIT_PARTNER:
        if (HasPartner()) {
            m_state++;
        }
        break;
    case STATE_DELAY:
        m_timer -= dt;
        if (m_timer <= 0.0f) {
            StageActionManager::Instance()->ChangeEntry(StageAction::Event, false);
            m_flags.Set(FLAG_DEMO_ACTIVE);
            PlaceCharacters();
            m_diablon->m_executer->SendAction(Parts::Action(s_events[m_eventId].m_action));
            StartCamera();
            m_state++;
        }
        break;
    case STATE_PLAYING:
        m_speed = 60.0f * dt;
        if (m_motion != 0 && !m_flags.Test(FLAG_GOAL_REQUESTED) && m_eventId == EVENT_DEFEAT &&
            m_frame >= m_motion->endFrame - 60.0f) {
            m_flags.Set(FLAG_GOAL_REQUESTED);
            StageActionManager::Instance()->ChangeEntry(StageAction::Goal, false);
        }
        if (m_motion == 0 || AdvanceMotionFrame(m_motion, &m_frame, &m_speed) != 0) {
            EndEvent();
            if (s_events[m_eventId].m_nextBehavior != Type::None) {
                m_diablon->m_executer->ChangeBehavior(
                    InitializeArgs(s_events[m_eventId].m_nextBehavior));
            }
        }
        break;
    }
}

bool Event::HasPartner() {
    return !m_diablon->m_partner.expired();
}

/* Preconditions: m_diablon and m_diablon->m_params must be non-null (EVENT_DEFEAT also requires
 * m_diablon->m_executer). */
void Event::StartEvent() {
    MessageManager *manager = MessageManager::Instance();
    switch (m_eventId) {
    case EVENT_INTRO:
        CreateCsdOneShot("CSDFiles/BChara_SandD", "bchara", "open");
        manager->EntryMessage(m_diablon->m_params->introMessageId, 0, 0, 0);
        break;
    case EVENT_TO_UNDER: {
        m_diablon->m_flags.Set(Diablon::FLAG_TO_UNDER);
        boost::shared_ptr<CharInfo> character = m_diablon->m_partner.lock();
        if (character.get() != 0) {
            character->ReceiveCommand(new ToUnderCommand());
        }
        break;
    }
    case EVENT_DEFEAT:
        if (m_flags.Test(FLAG_DEMO_ACTIVE)) {
            manager->Enable();
        }
        manager->EntryMessage(m_diablon->m_params->defeatMessageId1, 0, 1, 0);
        manager->EntryMessage(m_diablon->m_params->defeatMessageId2, 0, 0, 0);
        if (m_flags.Test(FLAG_DEMO_ACTIVE)) {
            manager->Disable();
        }
        m_diablon->m_executer->SendAction(Parts::Action(Parts::Action::TYPE_DEFEAT_START));
        fn_8034DF48(7, -2);
        break;
    }
}

/* Preconditions: m_diablon and m_diablon->m_params must be non-null. */
void Event::EndEvent() {
    MessageManager *manager = MessageManager::Instance();
    switch (m_eventId) {
    case EVENT_INTRO:
        /* EVENT_INTRO does nothing here. The case is listed: without it the compiler compares
         * against EVENT_DEFEAT first, where the original compares against EVENT_TO_UNDER first as
         * Update does. */
        break;
    case EVENT_TO_UNDER:
        if (m_flags.Test(FLAG_DEMO_ACTIVE)) {
            manager->Enable();
        }
        manager->EntryMessage(m_diablon->m_params->toUnderMessageId1, 0, 1, 0);
        manager->EntryMessage(m_diablon->m_params->toUnderMessageId2, 0, 0, 0);
        if (m_flags.Test(FLAG_DEMO_ACTIVE)) {
            manager->Disable();
        }
        break;
    case EVENT_DEFEAT:
        if (!m_flags.Test(FLAG_GOAL_REQUESTED)) {
            m_flags.Set(FLAG_GOAL_REQUESTED);
            StageActionManager::Instance()->ChangeEntry(StageAction::Goal, false);
        }
        break;
    }
}

/* Preconditions: m_diablon must be non-null. The callbacks bind this: the owner of m_cameraMode
 * must not call them after the behaviour is destroyed (the destructor only releases
 * m_cameraMode). */
void Event::StartCamera() {
    ResourceManager *resources = ResourceManager::Instance();
    int key = m_diablon->m_resourceKey;
    int motion = s_events[m_eventId].m_motion;
    if (motion < 0) {
        return;
    }
    m_motion = resources->GetCameraMotion(key, motion);
    m_cameraMode = SonicteamUSA::System::Camera::CreateCameraModeUser(0, 0);
    if (m_cameraMode.get() != 0) {
        m_cameraMode->m_switchOnCallback =
            CameraSwitchCallback(boost::bind(&Event::OnSwitchOn, this, _1));
        m_cameraMode->m_updateCallback =
            CameraUpdateCallback(boost::bind(&Event::OnUpdate, this, _1));
    }
    if (m_motion != 0) {
        m_frame = m_motion->startFrame;
    }
    m_request =
        CreateExternalCameraRequest(m_cameraMode, 0, PJSCamera::Adjust::None, 0,
                                    PJSCamera::Adjust::None, 0, CameraRequest::FLAG_RESET_START);
}

void Event::OnSwitchOn(SonicteamUSA::System::Camera::CameraModeUser::SwitchEventArgs &) {
    UpdateCamera();
}

void Event::OnUpdate(SonicteamUSA::System::Camera::CameraModeUser::UpdateEventArgs &) {
    UpdateCamera();
}

void Event::UpdateCamera() {
    if (m_motion != 0) {
        Matrix34 matrix = Matrix34::Translation(m_diablon->m_position);
        matrix.RotateY(m_diablon->m_rotation.y);
        ApplyCameraMotionToMode(m_cameraMode, m_motion, &matrix, m_frame);
    }
}

/* Preconditions: m_diablon must be non-null; m_eventId must be 0, 1 or 2. */
void Event::PlaceCharacters() {
    const EventDesc &event = s_events[m_eventId];
    m_diablon->m_position.x = event.m_position.x;
    m_diablon->m_position.y = event.m_position.y;
    m_diablon->m_position.z = event.m_position.z;
    m_diablon->m_rotation = Angle3(ToRadians(0.0f), ToRadians(180.0f), ToRadians(0.0f));

    boost::weak_ptr<CharInfo> character(m_diablon->m_partner);
    if (!character.expired()) {
        WarpCharacter(
            character,
            Vector3(event.m_characterPosition.x, event.m_characterPosition.y,
                    event.m_characterPosition.z),
            Angle3(DegreesToRadians(0.0f), DegreesToRadians(180.0f), DegreesToRadians(0.0f)));
    }
    boost::weak_ptr<CharInfo> target(m_diablon->m_target);
    if (!target.expired()) {
        WarpCharacter(
            target,
            Vector3(event.m_targetPosition.x, event.m_targetPosition.y, event.m_targetPosition.z),
            g_zeroRotation);
    }
}

boost::shared_ptr<BehaviorBase> Event::Create(const boost::shared_ptr<Diablon> &diablon) {
    return boost::shared_ptr<BehaviorBase>(new Event(diablon));
}

void Event::OnExecuterCreate(Executer::Impl *) {}
void Event::OnExecuterDestroy(Executer::Impl *) {}

const BehaviorDesc g_eventBehaviorDesc = {
    Event::Create,
    Event::OnExecuterCreate,
    Event::OnExecuterDestroy,
};

} // namespace Behavior
} // namespace Diablon
} // namespace Boss
