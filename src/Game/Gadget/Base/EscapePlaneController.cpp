/* EscapePlaneController::Controller (described in EscapePlaneController.h) and the path
 * control it owns, whose class is defined here. File name inferred from the namespace. Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The command handler is a boost::function object built with
 * boost::bind(&Controller::OnCommand, this, _1); its manager, invoker and copy functions come from
 * the boost headers. */
#include "Game/Gadget/Base/EscapePlaneController.h"
#include "Game/Math/AdjustAngle.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Common/CharCommand.h"
#include "Game/Common/CharCommandUnit.h"
#include "Game/Common/CharInfo.h"
#include "Game/Common/CharInfoTable.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetCommand.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Mission/Mission.h"
#include "Game/Path/PathCtrl.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/GameState/GameState.h"
#include "Game/Gadget/RailRoute.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Stage/StageManager.h"
#include "Game/Math/Geometry.h"
#include "Game/Mission/MissionManager.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"
#include <cmath>

/* Added to the yaw that the path gives: the plane faces backwards along it. */
static const float s_yawOffset = DegreesToRadians(180.0f);

static const char *s_name = "EscapePlane::Controller";

/* The routes that the ESCAPE_PLANE object follows in turn: two path numbers each. A SwitchCommand
 * switches the route it names to its other path, and the RAIL SWITCH gadget reads it. */
static const int ROUTE_COUNT = 11;
RailRoute g_escapePlaneRoutes[ROUTE_COUNT] = {
    {1, 1, 0, 1, false},   {2, 2, 0, 1, false},   {4, 3, 0, 0, true},    {5, 5, 0, 1, true},
    {6, 6, 0, 1, false},   {7, 7, 0, 1, false},   {8, 9, 0, 0, true},    {10, 10, 0, 1, true},
    {11, 11, 0, 1, false}, {12, 12, 0, 1, false}, {13, 13, 0, 1, false},
};

/* Added to the character's position after each placement (meaning unknown). */
static const Vector3 s_offset(0.186f, -59.141f, 6.969f);
/* The smallest yaw change that starts a turn (see EscapePlaneController::PathControl::Update). */
static const float s_turnThreshold = DegreesToRadians(5.0f);

namespace EscapePlaneController {

/* The 0x74-byte path-control object that EscapePlaneController::Controller owns at 0x38 (class
 * name inferred; no RTTI): where the ESCAPE_PLANE object is on the paths of the route table. The
 * PathCtrl is a member, not a base class, as in BKTankController.cpp's path control. Member and
 * method names are inferred from the code that uses them. */
class PathControl {
  public:
    /* Bit indices in m_flags (names inferred from Update, NextRoute, and SetRoute). */
    enum Flag {
        FLAG_TURNING = 1,          /* turning towards m_targetYaw in place */
        FLAG_PLACE_AT_DISTANCE = 2 /* place the character at m_distance on the next Update */
    };

    explicit PathControl(const boost::weak_ptr<CharInfo> &charInfo);

    /* Selects route if it is not before the current one, with fraction (from 0 to 1) of its path
     * as the distance, and sets FLAG_PLACE_AT_DISTANCE so that the next Update places the
     * character there. */
    void SetRoute(int route, float fraction);
    /* Goes on to the next route, keeping the speeds. Returns false when there is none or when
     * SetupPath returns false for it. Sets FLAG_TURNING when the route's turnInPlace is true;
     * otherwise places the character at the start of the path. */
    bool NextRoute(const boost::weak_ptr<CharInfo> &charInfo);
    /* Moves the character along the path; see the definition. Returns what AdvanceAlongPath
     * returns. */
    bool Update(const boost::weak_ptr<CharInfo> &charInfo);
    /* Sets the speed and the target speed to 2, then sets up the path of the current route
     * (switchedPath when PATH_SWITCHED is selected, otherwise defaultPath). When that path exists,
     * clears the distance, takes the yaw at its start as the target yaw and returns true. */
    bool SetupPath();

    /* 0x00 */ SonicteamUSA::System::PathCtrl m_path;
    /* 0x58 */ s32 m_route;      /* index into the route table */
    /* 0x5C */ float m_distance; /* along the current path */
    /* 0x60 */ float m_speed;    /* metres a second (inferred) */
    /* 0x64 */ float m_targetSpeed;
    /* 0x68 */ float field_0x68; /* the constructor clears it; nothing else in the file uses it */
    /* 0x6C */ float m_targetYaw;
    /* 0x70 */ BitSet32 m_flags; /* Flag bits (FLAG_TURNING, FLAG_PLACE_AT_DISTANCE) */
};
CHECK_SIZEOF(PathControl, 0x74);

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
        g_escapePlaneRoutes[i].selectedPath = RailRoute::PATH_DEFAULT;
    }
}

PathControl::PathControl(const boost::weak_ptr<CharInfo> &charInfo)
    : m_route(0), m_distance(0.0f), m_speed(2.0f), m_targetSpeed(2.0f), field_0x68(0.0f),
      m_targetYaw(0.0f) {
    ResetRoutes();
    SetupPath();
    if (boost::shared_ptr<CharInfo> info = charInfo.lock()) {
        PathManager::Instance()->AdvanceAlongPath(&m_path, 0.0f, PATH_DIRECTION_FORWARD,
                                                  &info->m_position, &info->m_rotation, false);
        info->m_rotation.y += s_yawOffset;
    }
    m_flags.Reset(FLAG_TURNING);
}

bool PathControl::SetupPath() {
    m_targetSpeed = 2.0f;
    m_speed = 2.0f;

    const RailRoute &route = g_escapePlaneRoutes[m_route];
    s32 pathNo;
    if (route.selectedPath == RailRoute::PATH_SWITCHED) {
        pathNo = route.switchedPath;
    } else {
        pathNo = route.defaultPath;
    }

    if (PathManager::Instance()->SelectPathByNumber(&m_path, pathNo)) {
        m_distance = 0.0f;
        m_path.MoveToStart();
        Vector3 position;
        Angle3 rotation;
        PathManager::Instance()->AdvanceAlongPath(&m_path, m_distance, PATH_DIRECTION_FORWARD,
                                                  &position, &rotation, false);
        m_targetYaw = rotation.y + s_yawOffset;
        return true;
    }
    return false;
}

bool PathControl::Update(const boost::weak_ptr<CharInfo> &charInfo) {
    if (boost::shared_ptr<CharInfo> info = charInfo.lock()) {
        if (m_flags.Test(FLAG_PLACE_AT_DISTANCE)) {
            m_path.MoveToStart();
            PathManager::Instance()->AdvanceAlongPath(&m_path, m_distance, PATH_DIRECTION_FORWARD,
                                                      &info->m_position, &info->m_rotation, false);
            info->m_rotation.y += s_yawOffset;
            m_targetYaw = info->m_rotation.y;
            m_flags.Reset(FLAG_PLACE_AT_DISTANCE);
        } else if (m_flags.Test(FLAG_TURNING) && m_targetYaw != info->m_rotation.y) {
            info->m_rotation.y =
                AdjustAngle(m_targetYaw, info->m_rotation.y, DegreesToRadians(0.5f));
            if (m_targetYaw == info->m_rotation.y) {
                m_flags.Reset(FLAG_TURNING);
            }
            Angle3 rotation;
            return PathManager::Instance()->AdvanceAlongPath(&m_path, 0.0f, PATH_DIRECTION_FORWARD,
                                                             &info->m_position, &rotation, false);
        } else {
            if (!GadgetUtility::IsEventAction()) {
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
            m_path.MoveToStart();
            Angle3 rotation;
            bool ended = PathManager::Instance()->AdvanceAlongPath(
                &m_path, m_distance, PATH_DIRECTION_FORWARD, &info->m_position, &rotation, false);
            rotation.y += s_yawOffset;
            if (std::fabs(rotation.y - info->m_rotation.y) >= s_turnThreshold) {
                m_flags.Set(FLAG_TURNING);
                m_targetYaw = rotation.y;
                AudioManager::Instance()->Play(SE_Z8047_PLANESTOP, &info->m_position, 0,
                                               SE_OPTION_POSITION);
            } else {
                info->m_rotation = rotation;
                AudioManager::Instance()->Play(SE_Z8046_PLANEMOVING_LP, &info->m_position, this,
                                               SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 2);
            }
            return ended;
        }
    }
    return false;
}

bool PathControl::NextRoute(const boost::weak_ptr<CharInfo> &charInfo) {
    m_route++;
    if (m_route >= ROUTE_COUNT) {
        return false;
    }

    float speed = m_speed;
    float targetSpeed = m_targetSpeed;
    bool result = SetupPath();
    m_speed = speed;
    m_targetSpeed = targetSpeed;

    if (g_escapePlaneRoutes[m_route].turnInPlace) {
        m_flags.Set(FLAG_TURNING);
    } else {
        m_flags.Reset(FLAG_TURNING);
        if (boost::shared_ptr<CharInfo> info = charInfo.lock()) {
            PathManager::Instance()->AdvanceAlongPath(&m_path, 0.0f, PATH_DIRECTION_FORWARD,
                                                      &info->m_position, &info->m_rotation, false);
            info->m_rotation.y += s_yawOffset;
        }
    }
    return result;
}

void PathControl::SetRoute(int route, float fraction) {
    if (route < m_route) {
        return;
    }
    m_route = route;
    SetupPath();
    if (0.0f <= fraction && fraction <= 1.0f) {
        m_distance = fraction * m_path.GetLength();
    }
    m_flags.Set(FLAG_PLACE_AT_DISTANCE);
}

Controller::Controller(Task *parent, boost::shared_ptr<PathObject> object) : Task(parent) {
    m_name = s_name;
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_ESCAPE_PLANE_CONTROLLER, CharInfo::CATEGORY_GADGET);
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

    if (m_pathControl) {
        delete m_pathControl;
        m_pathControl = 0;
    }

    if (m_object) {
        m_object->Finalize();
        m_object.reset();
    }
}

void Controller::Resume() {
    if (m_object) {
        m_object->Resume();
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
            IsStageInitialized() == true) {
            m_object->Initialize();
            m_state = STATE_MOVING;

            boost::weak_ptr<CharInfo> charInfo = m_object->GetCharInfo();

            m_pathControl = new PathControl(charInfo);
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
        if (!m_object || m_waitTime > 0.0f) {
            break;
        }

        bool pathEnded = false;

        if (!m_flags.Test(FLAG_STOPPED)) {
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
        if (m_object) {
            m_object->Update(dt);
        }
        boost::shared_ptr<Mission::Mission> mission =
            MissionManager::Instance()->GetMission(Mission::Type::Dark).lock();

        if (mission) {
            mission->AddCount(1, Mission::Counter::Success);
        }
        m_state = STATE_DONE;
        break;
    }
    case STATE_ENDED: {
        if (m_object) {
            m_object->Update(dt);
        }
        boost::shared_ptr<Mission::Mission> mission =
            MissionManager::Instance()->GetMission(Mission::Type::Dark).lock();

        if (mission) {
            mission->Fail();
        }
        m_state = STATE_DONE;
        break;
    }
    case STATE_DONE:
        if (m_object) {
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

        if (moveStart) {
            m_waitTime = 0.0f;
            m_flags.Reset(FLAG_STOPPED);
        }
        break;
    }
    case GadgetCommand::GadgetCommand::TYPE_MOVE_END: {
        GadgetCommand::MoveEndCommand *moveEnd =
            dynamic_cast<GadgetCommand::MoveEndCommand *>(&command);

        if (moveEnd) {
            m_waitTime = moveEnd->m_waitTime;
            if (m_waitTime <= 0.0f) {
                m_flags.Set(FLAG_STOPPED);
            }
        }
        break;
    }
    case CharCommand::TYPE_SWITCH: {
        SwitchCommand *switchCommand = dynamic_cast<SwitchCommand *>(&command);

        if (switchCommand && m_pathControl) {
            s32 route = switchCommand->m_userData;

            if (0 <= route && route < ROUTE_COUNT) {
                g_escapePlaneRoutes[route].selectedPath =
                    g_escapePlaneRoutes[route].selectedPath == RailRoute::PATH_SWITCHED
                        ? RailRoute::PATH_DEFAULT
                        : RailRoute::PATH_SWITCHED;
            }
        }
        break;
    }
    case CharCommand::TYPE_ACCELERATE: {
        AccelerateCommand *accelerate = dynamic_cast<AccelerateCommand *>(&command);

        if (accelerate) {
            if (m_pathControl) {
                m_pathControl->m_targetSpeed = accelerate->m_acceleration.x;
            }
            m_flags.Reset(FLAG_STOPPED);
        }
        break;
    }
    case CharCommand::TYPE_SET_POSITION: {
        SetPositionCommand *setPosition = dynamic_cast<SetPositionCommand *>(&command);

        if (setPosition) {
            int route = static_cast<int>(setPosition->m_position.x);
            float fraction = setPosition->m_position.y;

            if (m_pathControl) {
                m_pathControl->SetRoute(route, fraction);
            }
            m_flags.Reset(FLAG_STOPPED);
        }
        break;
    }
    }
}

} // namespace EscapePlaneController
