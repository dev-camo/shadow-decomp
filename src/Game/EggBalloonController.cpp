/* EggBalloonController::Controller (described in Game/EggBalloonController.h) and the path control
 * it owns, whose class is defined here, as in BKTankController.cpp. File name inferred from the
 * namespace. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first).
 *
 * The command handler is a boost::function object built with
 * boost::bind(&Controller::OnCommand, this, _1); its manager, invoker and copy functions come from
 * the boost headers. */
#include "Game/EggBalloonController.h"
#include "Game/CharCommand.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/CharInfoTable.h"
#include "Game/GadgetCharInfo.h"
#include "Game/GadgetCommand.h"
#include "Game/Mission.h"
#include "Game/PathCtrl.h"
#include "Game/CharCommonCommand.h"
#include "Game/AngleConversion.h"
#include "Game/GameState.h"
#include "Game/RailRoute.h"
#include "Game/ResourceManager.h"
#include "Game/AudioManager.h"
#include "Game/GadgetParticleCtrl.h"
#include "Game/GadgetUtility.h"
#include "Game/StageManager.h"
#include "Game/MissionManager.h"
#include "Game/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

static const char *s_name = "EggBalloon::Controller";

/* The angle (radians) by which the controller turns the object's character info about y on each
 * path update. */
static float s_turnStep = DegreesToRadians(180.0f);

/* The routes that the EGG_BALLOON object follows in turn: two path numbers each, switchedPath used
 * while switched is 1. A SwitchCommand toggles switched of the route it names. */
static const int ROUTE_COUNT = 5;
static RailRoute s_routes[ROUTE_COUNT] = {
    {100, 100, 0, 1, false}, {101, 101, 0, 1, false}, {102, 102, 0, 1, false},
    {103, 103, 0, 1, false}, {104, 104, 0, 1, false},
};

namespace EggBalloonController {

/* The 0x6C-byte path-control object that EggBalloonController::Controller owns at 0x38 (class name
 * inferred; no RTTI): where the EGG_BALLOON object is on the paths of the route table, as the
 * BK_TANK controller's BKTankController::PathControl does without its acceleration. The PathCtrl
 * is a member for the same reason as there. Member and method names are inferred from the code
 * that uses them. */
class PathControl {
  public:
    /* Clears switched on all routes and sets up the path of the first. */
    PathControl();

    /* Selects the route and calls SetupPath when the route is not before the current one; then
     * a fraction from 0 to 1 sets the distance to that fraction of what GetLength returns for
     * the path. */
    void SetRoute(int route, float fraction);
    /* Goes on to the next route. Returns false when there is none (the route number stays one
     * past the last) or when SetupPath returns false for it. */
    bool NextRoute();
    /* Returns false when charInfo has expired. Otherwise, unless GadgetUtility::IsEventAction
     * returns true, moves the speed towards the target speed by the scaled frame time
     * (g_gameState.frameTime.character.time), not past it, and adds 20 * speed * that time to the
     * distance; then moves the character info's position and rotation to that distance along the
     * path with AdvanceAlongPath, whose result it returns. */
    bool Update(boost::weak_ptr<CharInfo> charInfo);
    /* Sets the speed and the target speed to 0.5, then sets up the path of the current route
     * (switchedPath when switched is 1, otherwise defaultPath). When that path exists, clears the
     * distance and returns true. */
    bool SetupPath();

    /* 0x00 */ SonicteamUSA::System::PathCtrl m_path;
    /* 0x58 */ s32 m_route;      /* index into the route table */
    /* 0x5C */ float m_distance; /* along the current path */
    /* 0x60 */ float m_speed;
    /* 0x64 */ float m_targetSpeed;
    /* 0x68 */ float field_0x68; /* the constructor clears it; nothing else in the file uses it */
};
CHECK_SIZEOF(PathControl, 0x6C);

PathControl::PathControl()
    : m_route(0), m_distance(0.0f), m_speed(0.5f), m_targetSpeed(0.5f), field_0x68(0.0f) {
    for (int i = 0; i < ROUTE_COUNT; i++) {
        s_routes[i].switched = 0;
    }
    SetupPath();
}

bool PathControl::SetupPath() {
    m_targetSpeed = 0.5f;
    m_speed = 0.5f;

    const RailRoute &route = s_routes[m_route];
    s32 pathNo = route.switched == 1 ? route.switchedPath : route.defaultPath;

    if (PathManager::Instance()->SelectPathByNumber(&m_path, pathNo)) {
        m_distance = 0.0f;
        m_path.MoveToStart();
        return true;
    }
    return false;
}

bool PathControl::Update(boost::weak_ptr<CharInfo> charInfo) {
    if (boost::shared_ptr<CharInfo> info = charInfo.lock()) {
        if (!GadgetUtility::IsEventAction()) {
            if (m_targetSpeed > m_speed) {
                m_speed += g_gameState.frameTime.character.time;
                if (m_speed > m_targetSpeed) {
                    m_speed = m_targetSpeed;
                }
            } else if (m_targetSpeed < m_speed) {
                m_speed -= g_gameState.frameTime.character.time;
                if (m_speed < m_targetSpeed) {
                    m_speed = m_targetSpeed;
                }
            }
            m_distance += g_gameState.frameTime.character.time * (20.0f * m_speed);
        }
        m_path.MoveToStart();
        return PathManager::Instance()->AdvanceAlongPath(&m_path, m_distance,
                                                         PATH_DIRECTION_FORWARD, &info->m_position,
                                                         &info->m_rotation, true);
    }
    return false;
}

bool PathControl::NextRoute() {
    m_route++;
    if (m_route >= ROUTE_COUNT) {
        return false;
    }
    return SetupPath();
}

void PathControl::SetRoute(int route, float fraction) {
    if (route >= m_route) {
        m_route = route;
        SetupPath();
        if (0.0f <= fraction && fraction <= 1.0f) {
            m_distance = fraction * m_path.GetLength();
        }
    }
}

Controller::Controller(Task *parent, boost::shared_ptr<PathObject> object) : Task(parent) {
    m_name = s_name;
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_EGG_BALLOON_CONTROLLER, CharInfo::CATEGORY_GADGET);
    CharInfoTableSingleton::Instance()->Add(m_charInfo);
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
    CharInfoTableSingleton::Instance()->Remove(m_charInfo);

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
}

void Controller::Update(float dt) {
    if (!GadgetUtility::IsEventAction()) {
        m_waitTime -= dt;
        if (m_waitTime < 0.0f) {
            m_waitTime = 0.0f;
            if (m_flags.Test(FLAG_WAITING)) {
                m_flags.Reset(FLAG_WAITING);
            }
        }
    }

    switch (m_state) {
    case STATE_LOADING:
        if (ResourceManager::Instance()->GetLoadState(RESOURCE_STAGE_GADGET) ==
                Resource::LOAD_FINISHED &&
            IsStageInitialized() == true) {
            m_object->Initialize();
            m_state = STATE_MOVING;
            m_pathControl = new PathControl();

            boost::weak_ptr<CharInfo> charInfo = m_object->GetCharInfo();

            m_pathControl->Update(charInfo);
            if (boost::shared_ptr<CharInfo> info = charInfo.lock()) {
                info->m_rotation.y += s_turnStep;
                info->m_rotation.x = 0.0f;
                info->m_rotation.z = 0.0f;
            }
            m_object->UpdateModelMatrix();
        }
        break;
    case STATE_MOVING: {
        if (m_object.get() == 0) {
            break;
        }

        bool pathEnded = false;

        if (!m_flags.Test(FLAG_WAITING) && !m_flags.Test(FLAG_STOPPED)) {
            boost::weak_ptr<CharInfo> charInfo = m_object->GetCharInfo();

            pathEnded = m_pathControl->Update(charInfo);
            if (boost::shared_ptr<CharInfo> info = charInfo.lock()) {
                info->m_rotation.y += s_turnStep;
                info->m_rotation.x = 0.0f;
                info->m_rotation.z = 0.0f;
                AudioManager::Instance()->Play(SE_Z5076_EBENGINE, &info->m_position, this,
                                               SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 2);
            }
        }
        m_object->UpdateModelMatrix();
        m_object->Update(dt);

        if (pathEnded && !m_pathControl->NextRoute()) {
            m_state = STATE_ROUTES_ENDED;
        }

        if (m_object->IsFinished()) {
            m_state = STATE_FINISHED;
        }
        break;
    }
    case STATE_FINISHED:
        if (m_object.get() != 0) {
            m_object->Update(dt);
        }
        {
            boost::shared_ptr<Mission::Mission> mission =
                MissionManager::Instance()->GetMission(Mission::Type::Hero).lock();

            if (mission.get() != 0) {
                mission->AddCount(1, Mission::Counter::Success);
            }
            m_state = STATE_DONE;
        }
        break;
    case STATE_ROUTES_ENDED:
        if (m_object.get() != 0) {
            m_object->Update(dt);
        }
        {
            boost::shared_ptr<Mission::Mission> mission =
                MissionManager::Instance()->GetMission(Mission::Type::Hero).lock();

            if (mission.get() != 0) {
                mission->Fail();
            }
            m_state = STATE_DONE;
        }
        break;
    case STATE_DONE:
        if (m_object.get() != 0) {
            m_object->Update(dt);
        }
        break;
    }
}

void Controller::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case GadgetCommand::GadgetCommand::TYPE_MOVE_START: {
        GadgetCommand::MoveStartCommand *moveStart =
            dynamic_cast<GadgetCommand::MoveStartCommand *>(&command);

        if (moveStart != 0) {
            m_waitTime = 0.0f;
            m_flags.Reset(FLAG_WAITING);
            m_flags.Reset(FLAG_STOPPED);
        }
        break;
    }
    case GadgetCommand::GadgetCommand::TYPE_MOVE_END: {
        GadgetCommand::MoveEndCommand *moveEnd =
            dynamic_cast<GadgetCommand::MoveEndCommand *>(&command);

        if (moveEnd != 0) {
            m_waitTime = moveEnd->m_waitTime;
            if (m_waitTime > 0.0f) {
                m_flags.Set(FLAG_WAITING);
            } else {
                m_flags.Set(FLAG_STOPPED);
            }
        }
        break;
    }
    case CharCommand::TYPE_SWITCH: {
        SwitchCommand *switchCommand = dynamic_cast<SwitchCommand *>(&command);

        if (switchCommand != 0 && m_pathControl != 0) {
            s32 route = switchCommand->m_userData;

            if (route >= 0 && route < ROUTE_COUNT) {
                s_routes[route].switched = s_routes[route].switched == 1 ? 0 : 1;
            }
        }
        break;
    }
    case CharCommand::TYPE_ACCELERATE: {
        AccelerateCommand *accelerate = dynamic_cast<AccelerateCommand *>(&command);

        if (accelerate != 0) {
            if (m_pathControl != 0) {
                m_pathControl->m_targetSpeed = accelerate->m_acceleration.x;
            }
            m_flags.Reset(FLAG_WAITING);
        }
        break;
    }
    case CharCommand::TYPE_SET_POSITION: {
        SetPositionCommand *setPosition = dynamic_cast<SetPositionCommand *>(&command);

        if (setPosition != 0) {
            int route = static_cast<int>(setPosition->m_position.x);
            float fraction = setPosition->m_position.y;

            if (m_pathControl != 0) {
                m_pathControl->SetRoute(route, fraction);
            }
            m_flags.Reset(FLAG_WAITING);
        }
        break;
    }
    case GadgetCommand::GadgetCommand::TYPE_ATTACK_START:
        if (m_object.get() != 0) {
            m_object->OnCommand(command);
        }
        break;
    case GadgetCommand::GadgetCommand::TYPE_ATTACK_END:
        if (m_object.get() != 0) {
            m_object->OnCommand(command);
        }
        break;
    }
}

} // namespace EggBalloonController
