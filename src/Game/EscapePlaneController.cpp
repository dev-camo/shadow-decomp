/* EscapePlaneController::Controller (described in Game/EscapePlaneController.h) and the path
 * control it owns, whose class is defined here. File name inferred from the namespace. Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The command handler is a boost::function object built with
 * boost::bind(&Controller::OnCommand, this, _1); its manager, invoker and copy functions come from
 * the boost headers. */
#include "Game/EscapePlaneController.h"
#include "Game/AngleConversion.h"
#include "Game/CharCommand.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/GadgetCharInfo.h"
#include "Game/GadgetCommand.h"
#include "Game/MetersToUnits.h"
#include "Game/Mission.h"
#include "Game/PathCtrl.h"
#include "Game/PlayerCommands.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/UnkCharInfoTable_800DDF20.h"
#include "Game/GameState.h"
#include "Game/UnkRailRoute_8054B8E0.h"
#include "Game/ResourceManager.h"
#include "Game/AudioManager.h"
#include "Game/GadgetParticleCtrl.h"
#include "Game/fn_80177CF8.h"
#include "Game/fn_8012773C.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/MissionManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

static const char *s_name = "EscapePlane::Controller";

/* The routes that the ESCAPE_PLANE object follows in turn: two path numbers each, the second used
 * while the word at 0x8 is 1. A SwitchCommand toggles that word of the route it names, and the
 * RAIL SWITCH gadget reads it. */
static const int ROUTE_COUNT = 11;
UnkRailRoute_8054B8E0 lbl_8054B8E0[ROUTE_COUNT] = {
    {1, 1, 0, {1, 0, 0, 0}},   {2, 2, 0, {1, 0, 0, 0}},   {4, 3, 0, {0, 1, 0, 0}},
    {5, 5, 0, {1, 1, 0, 0}},   {6, 6, 0, {1, 0, 0, 0}},   {7, 7, 0, {1, 0, 0, 0}},
    {8, 9, 0, {0, 1, 0, 0}},   {10, 10, 0, {1, 1, 0, 0}}, {11, 11, 0, {1, 0, 0, 0}},
    {12, 12, 0, {1, 0, 0, 0}}, {13, 13, 0, {1, 0, 0, 0}},
};

/* Added to the yaw that the path gives: the plane faces backwards along it. */
static float s_yawOffset = DegreesToRadians(180.0f);
/* Added to the character's position after each placement (meaning unknown). */
static Vector3 s_offset(0.186f, -59.141f, 6.969f);
/* The smallest yaw change that starts a turn (see UnkPathCtrl_8025FE00::Update). */
static float s_turnThreshold = DegreesToRadians(5.0f);

/* The 0x74-byte object that EscapePlaneController::Controller owns at 0x38 (placeholder name; the
 * original class is unknown): where the ESCAPE_PLANE object is on the paths of the route table.
 * The PathCtrl is a member, not a base class, as in BKTankController.cpp's path control. Member
 * and method names are inferred from the code that uses them. */
class UnkPathCtrl_8025FE00 {
  public:
    explicit UnkPathCtrl_8025FE00(const boost::weak_ptr<CharInfo> &charInfo);

    /* Selects route if it is not before the current one, with fraction (from 0 to 1) of its path
     * as the distance, and sets flag 2 so that the next Update places the character there. */
    void SetRoute(int route, float fraction);
    /* Goes on to the next route, keeping the speeds. Returns false when there is none or when
     * SetupPath returns false for it. Sets flag 1 when the route's byte at 0xD is set; otherwise
     * places the character at the start of the path. */
    bool NextRoute(const boost::weak_ptr<CharInfo> &charInfo);
    /* Moves the character along the path; see the definition. Returns what AdvanceAlongPath
     * returns. */
    bool Update(const boost::weak_ptr<CharInfo> &charInfo);
    /* Sets the speed and the target speed to 2, then sets up the path of the current route (the
     * route's second path number when its switch word is 1, otherwise its first). When that path
     * exists, clears the distance, takes the yaw at its start as the target yaw and returns
     * true. */
    bool SetupPath();

    /* 0x00 */ SonicteamUSA::System::PathCtrl m_path;
    /* 0x58 */ s32 m_route;      /* index into the route table */
    /* 0x5C */ float m_distance; /* along the current path */
    /* 0x60 */ float m_speed;    /* metres a second (inferred) */
    /* 0x64 */ float m_targetSpeed;
    /* 0x68 */ float field_0x68; /* the constructor clears it; nothing else in the file uses it */
    /* 0x6C */ float m_targetYaw;
    /* bit 1: turning towards m_targetYaw in place; bit 2: place the character at the distance */
    /* 0x70 */ UnkBitFlags_80014E04 m_flags;
};
CHECK_SIZEOF(UnkPathCtrl_8025FE00, 0x74);

/* Switches every route back to its first path number.
 * Matching workaround: the function is inferred, name included; every release expands it in the
 * constructor and none has a copy. The original copies the stored zero into the table offset
 * (mr r3,r6 at 0x8025FE54, USA (GUPE8P)). With the loop written out in the constructor, the
 * compiler copies the offset's zero into the stored one instead. None of 16 forms gives the
 * original's code: other types for the counter, while and do-while loops, loops downwards and over
 * a pointer, the route through a reference or a pointer, the zero from a variable. The same loop
 * in EggBalloonController.cpp gives it either way, because that constructor stores a zero right in
 * front of the loop. Revisit if a build with a copy turns up. */
static inline void ResetRoutes() {
    for (int i = 0; i < ROUTE_COUNT; i++) {
        lbl_8054B8E0[i].field_0x8 = 0;
    }
}

UnkPathCtrl_8025FE00::UnkPathCtrl_8025FE00(const boost::weak_ptr<CharInfo> &charInfo)
    : m_route(0), m_distance(0.0f), m_speed(2.0f), m_targetSpeed(2.0f), field_0x68(0.0f),
      m_targetYaw(0.0f) {
    ResetRoutes();
    SetupPath();
    if (boost::shared_ptr<CharInfo> info = charInfo.lock()) {
        UnkPathManager_8001B494::Instance()->AdvanceAlongPath(&m_path, 0, &info->m_position, 0.0f,
                                                              &info->m_rotation, 0);
        info->m_rotation.y += s_yawOffset;
    }
    m_flags.Reset(1);
}

bool UnkPathCtrl_8025FE00::SetupPath() {
    m_targetSpeed = 2.0f;
    m_speed = 2.0f;

    const UnkRailRoute_8054B8E0 &route = lbl_8054B8E0[m_route];
    s32 pathNo = route.field_0x8 == 1 ? route.field_0x4 : route.field_0x0;

    if (UnkPathManager_8001B494::Instance()->SelectPathByNumber(&m_path, pathNo)) {
        m_distance = 0.0f;
        m_path.MoveToLinkStart();
        Vector3 position;
        UnkRotation3 rotation;
        UnkPathManager_8001B494::Instance()->AdvanceAlongPath(&m_path, 0, &position, m_distance,
                                                              &rotation, 0);
        m_targetYaw = rotation.y + s_yawOffset;
        return true;
    }
    return false;
}

bool UnkPathCtrl_8025FE00::Update(const boost::weak_ptr<CharInfo> &charInfo) {
    if (boost::shared_ptr<CharInfo> info = charInfo.lock()) {
        if (m_flags.Test(2)) {
            m_path.MoveToLinkStart();
            UnkPathManager_8001B494::Instance()->AdvanceAlongPath(&m_path, 0, &info->m_position,
                                                                  m_distance, &info->m_rotation, 0);
            info->m_rotation.y += s_yawOffset;
            m_targetYaw = info->m_rotation.y;
            m_flags.Reset(2);
        } else if (m_flags.Test(1) && m_targetYaw != info->m_rotation.y) {
            info->m_rotation.y =
                fn_8012773C(m_targetYaw, info->m_rotation.y, DegreesToRadians(0.5f));
            if (m_targetYaw == info->m_rotation.y) {
                m_flags.Reset(1);
            }
            UnkRotation3 rotation;
            return UnkPathManager_8001B494::Instance()->AdvanceAlongPath(
                &m_path, 0, &info->m_position, 0.0f, &rotation, 0);
        } else {
            if (!fn_80169CD0()) {
                if (m_targetSpeed > m_speed) {
                    m_speed += 5.0f * g_gameState.frameTime.character.time;
                    if (m_speed > m_targetSpeed) {
                        m_speed = m_targetSpeed;
                    }
                } else if (m_targetSpeed < m_speed) {
                    m_speed -= 5.0f * g_gameState.frameTime.character.time;
                    if (m_speed < m_targetSpeed) {
                        m_speed = m_targetSpeed;
                    }
                }
                m_distance += g_gameState.frameTime.character.time * MetersToUnits(m_speed);
            }
            m_path.MoveToLinkStart();
            UnkRotation3 rotation;
            bool ended = UnkPathManager_8001B494::Instance()->AdvanceAlongPath(
                &m_path, 0, &info->m_position, m_distance, &rotation, 0);
            rotation.y += s_yawOffset;
            if (fn_8000A980(rotation.y - info->m_rotation.y) >= s_turnThreshold) {
                m_flags.Set(1);
                m_targetYaw = rotation.y;
                AudioManager::Instance()->Play(0x782F, &info->m_position, 0, SE_OPTION_POSITION);
            } else {
                info->m_rotation = rotation;
                AudioManager::Instance()->Play(0x782E, &info->m_position, this,
                                               SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 2);
            }
            return ended;
        }
    }
    return false;
}

bool UnkPathCtrl_8025FE00::NextRoute(const boost::weak_ptr<CharInfo> &charInfo) {
    m_route++;
    if (m_route >= ROUTE_COUNT) {
        return false;
    }

    float speed = m_speed;
    float targetSpeed = m_targetSpeed;
    bool result = SetupPath();
    m_speed = speed;
    m_targetSpeed = targetSpeed;

    if (lbl_8054B8E0[m_route].field_0xC[1]) {
        m_flags.Set(1);
    } else {
        m_flags.Reset(1);
        if (boost::shared_ptr<CharInfo> info = charInfo.lock()) {
            UnkPathManager_8001B494::Instance()->AdvanceAlongPath(&m_path, 0, &info->m_position,
                                                                  0.0f, &info->m_rotation, 0);
            info->m_rotation.y += s_yawOffset;
        }
    }
    return result;
}

void UnkPathCtrl_8025FE00::SetRoute(int route, float fraction) {
    if (route < m_route) {
        return;
    }
    m_route = route;
    SetupPath();
    if (0.0f <= fraction && fraction <= 1.0f) {
        m_distance = fraction * m_path.GetLength();
    }
    m_flags.Set(2);
}

namespace EscapePlaneController {

Controller::Controller(Task *parent, boost::shared_ptr<PathObject> object) : Task(parent) {
    m_name = s_name;
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_ESCAPE_PLANE_CONTROLLER, CharInfo::CATEGORY_GADGET);
    fn_801DCD8C(CharInfoTableSingleton::Instance(), m_charInfo);
    m_charInfo->PrepareReceiveCommand();
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&Controller::OnCommand, this, _1));
    m_object = object;
    m_state = STATE_LOADING;
    m_waitTime = 0.0f;
    m_pathControl = 0;
    m_flags.Clear();
}

Controller::~Controller() {
    fn_801DCCF4(CharInfoTableSingleton::Instance(), m_charInfo);

    if (m_pathControl != 0) {
        delete m_pathControl;
        m_pathControl = 0;
    }

    if (m_object.get() != 0) {
        m_object->UnkSlot3();
        m_object.reset();
    }
}

void Controller::Resume() {
    if (m_object.get() != 0) {
        m_object->UnkSlot8();
    }
    m_state = STATE_MOVING;
}

void Controller::Update(float dt) {
    m_waitTime -= dt;
    if (m_waitTime < 0.0f) {
        m_waitTime = 0.0f;
    }

    switch (m_state) {
    case STATE_LOADING:
        if (ResourceManager::Instance()->GetLoadState(RESOURCE_STAGE_GADGET) ==
                Resource::LOAD_FINISHED &&
            fn_80177CF8() == 1) {
            m_object->Initialize();
            m_state = STATE_MOVING;

            boost::weak_ptr<CharInfo> charInfo = m_object->GetCharInfo();

            m_pathControl = new UnkPathCtrl_8025FE00(charInfo);
            m_pathControl->Update(charInfo);
            if (boost::shared_ptr<CharInfo> info = charInfo.lock()) {
                info->m_position += s_offset;
                info->m_rotation.x = 0.0f;
                info->m_rotation.z = 0.0f;
            }
            m_object->UpdateModelMatrix();
        }
        break;
    case STATE_MOVING: {
        if (m_object.get() == 0 || m_waitTime > 0.0f) {
            break;
        }

        bool pathEnded = false;

        if (!m_flags.Test(0)) {
            boost::weak_ptr<CharInfo> charInfo = m_object->GetCharInfo();

            pathEnded = m_pathControl->Update(charInfo);
            if (boost::shared_ptr<CharInfo> info = charInfo.lock()) {
                info->m_position += s_offset;
                info->m_rotation.x = 0.0f;
                info->m_rotation.z = 0.0f;
            }
        }
        m_object->UpdateModelMatrix();
        m_object->Update(dt);

        if (pathEnded) {
            boost::weak_ptr<CharInfo> charInfo = m_object->GetCharInfo();

            if (!m_pathControl->NextRoute(charInfo)) {
                m_state = STATE_ENDED;
            }
        }

        if (m_object->IsFinished()) {
            m_state = STATE_FINISHED;
        }
        break;
    }
    case STATE_FINISHED: {
        if (m_object.get() != 0) {
            m_object->Update(dt);
        }
        boost::shared_ptr<Mission::Mission> mission =
            fn_800740E4(MissionManager::Instance(), MISSION_DARK).lock();

        if (mission.get() != 0) {
            mission->AddCount(1, 0);
        }
        m_state = STATE_DONE;
        break;
    }
    case STATE_ENDED: {
        if (m_object.get() != 0) {
            m_object->Update(dt);
        }
        boost::shared_ptr<Mission::Mission> mission =
            fn_800740E4(MissionManager::Instance(), MISSION_DARK).lock();

        if (mission.get() != 0) {
            mission->fn_8016B270();
        }
        m_state = STATE_DONE;
        break;
    }
    case STATE_DONE:
        if (m_object.get() != 0) {
            m_object->Update(dt);
        }
        break;
    }
}

void Controller::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case 0x301: {
        GadgetCommand::MoveStartCommand *moveStart =
            dynamic_cast<GadgetCommand::MoveStartCommand *>(&command);

        if (moveStart != 0) {
            m_waitTime = 0.0f;
            m_flags.Reset(0);
        }
        break;
    }
    case 0x302: {
        GadgetCommand::MoveEndCommand *moveEnd =
            dynamic_cast<GadgetCommand::MoveEndCommand *>(&command);

        if (moveEnd != 0) {
            m_waitTime = moveEnd->m_waitTime;
            if (m_waitTime <= 0.0f) {
                m_flags.Set(0);
            }
        }
        break;
    }
    case 9: {
        SwitchCommand *switchCommand = dynamic_cast<SwitchCommand *>(&command);

        if (switchCommand != 0 && m_pathControl != 0) {
            s32 route = switchCommand->m_route;

            if (route >= 0 && route < ROUTE_COUNT) {
                lbl_8054B8E0[route].field_0x8 = lbl_8054B8E0[route].field_0x8 == 1 ? 0 : 1;
            }
        }
        break;
    }
    case 6: {
        AccelerateCommand *accelerate = dynamic_cast<AccelerateCommand *>(&command);

        if (accelerate != 0) {
            if (m_pathControl != 0) {
                m_pathControl->m_targetSpeed = accelerate->m_acceleration.x;
            }
            m_flags.Reset(0);
        }
        break;
    }
    case 2: {
        SetPositionCommand *setPosition = dynamic_cast<SetPositionCommand *>(&command);

        if (setPosition != 0) {
            int route = static_cast<int>(setPosition->m_position.x);
            float fraction = setPosition->m_position.y;

            if (m_pathControl != 0) {
                m_pathControl->SetRoute(route, fraction);
            }
            m_flags.Reset(0);
        }
        break;
    }
    }
}

} // namespace EscapePlaneController
