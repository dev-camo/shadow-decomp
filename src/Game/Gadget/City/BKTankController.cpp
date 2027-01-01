/* BKTankController::Controller (described in BKTankController.h) and the path control it
 * owns, whose class is defined here. File name inferred from the namespace. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first).
 *
 * The command handler is a boost::function object built with
 * boost::bind(&Controller::OnCommand, this, _1); its manager, invoker and copy functions come from
 * the boost headers. */
#include "Game/Gadget/City/BKTankController.h"
#include "Game/Common/CharCommand.h"
#include "Game/Common/CharCommandUnit.h"
#include "Game/Common/CharInfo.h"
#include "Game/Common/CharInfoTable.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetCommand.h"
#include "Game/Mission/Mission.h"
#include "Game/Path/PathCtrl.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/GameState/GameState.h"
#include "Game/Gadget/RailRoute.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Stage/StageManager.h"
#include "Game/Mission/MissionManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

static const char *s_name = "BKTank::Controller";

/* The routes that the BK_TANK object follows in turn: two path numbers each. A SwitchCommand
 * switches the route it names to its other path. */
static const int ROUTE_COUNT = 4;
static RailRoute s_routes[ROUTE_COUNT] = {
    {100, 100, 0, 1, false},
    {101, 101, 0, 1, false},
    {102, 102, 0, 1, false},
    {104, 104, 0, 1, false},
};

namespace BKTankController {

/* The 0x70-byte path-control object that BKTankController::Controller owns at 0x38 (class name
 * inferred; no RTTI): where the BK_TANK object is on the paths of the route table. Its constructor
 * (0x80322450) constructs a SonicteamUSA::System::PathCtrl at its start and sets the words at 0x58
 * to 0x6C. The PathCtrl is a member, not a base class: the controller's destructor passes -1 to
 * PathCtrl's destructor for it (0x80321A98), as it does for the members it destroys, and 0 to the
 * destructor of its own Task base (0x80321AF0); with PathCtrl as a base class the compiler passes
 * 0 there. Member and method names are inferred from the code that uses them. */
class PathControl {
  public:
    PathControl();

    /* Does nothing when there is a hero mission and it has failed. Otherwise selects the route and
     * calls SetupPath; then, whether or not the path exists, a fraction from 0 to 1 sets the
     * distance to that fraction of what GetLength returns for the path. */
    void SetRoute(int route, float fraction);
    /* Goes on to the next route. Returns false when there is none (the route number stays one
     * past the last) or when SetupPath returns false for it. */
    bool NextRoute();
    /* Does nothing and returns false while GadgetUtility::IsEventAction returns true or when
     * charInfo has expired. Otherwise takes speed * dt + 0.5 * acceleration * dt * dt as the step
     * and changes the speed by acceleration * dt (added while the target speed is higher,
     * subtracted while it is lower); when that passes the target speed, the speed becomes the
     * target speed and the step that speed times dt. Adds the step to the distance and moves the
     * character info's position and rotation to that distance along the path with AdvanceAlongPath,
     * whose result it returns. */
    bool Update(float dt, boost::weak_ptr<CharInfo> charInfo);
    /* Sets the speed and the target speed to 150 and the acceleration to 0, then sets up the path
     * of the current route (switchedPath when PATH_SWITCHED is selected, otherwise defaultPath).
     * When that path exists, clears the distance and returns true. */
    bool SetupPath();
    /* 0x00 */ SonicteamUSA::System::PathCtrl m_path;
    /* 0x58 */ s32 m_route;      /* index into the route table */
    /* 0x5C */ float m_distance; /* along the current path */
    /* 0x60 */ float m_speed;
    /* 0x64 */ float m_targetSpeed;
    /* 0x68 */ float m_acceleration; /* see Update */
    /* 0x6C */ float field_0x6C; /* the constructor clears it; nothing else in the file uses it */
};
CHECK_SIZEOF(PathControl, 0x70);

PathControl::PathControl()
    : m_route(0), m_distance(0.0f), m_speed(150.0f), m_targetSpeed(150.0f), m_acceleration(0.0f),
      field_0x6C(0.0f) {
    SetupPath();
}

bool PathControl::SetupPath() {
    m_targetSpeed = 150.0f;
    m_speed = 150.0f;
    m_acceleration = 0.0f;

    const RailRoute &route = s_routes[m_route];
    s32 pathNo;
    if (route.selectedPath == RailRoute::PATH_SWITCHED) {
        pathNo = route.switchedPath;
    } else {
        pathNo = route.defaultPath;
    }

    if (PathManager::Instance()->SelectPathByNumber(&m_path, pathNo)) {
        m_distance = 0.0f;
        m_path.MoveToStart();
        return true;
    }
    return false;
}

bool PathControl::Update(float dt, boost::weak_ptr<CharInfo> charInfo) {
    if (GadgetUtility::IsEventAction()) {
        return false;
    }

    if (boost::shared_ptr<CharInfo> info = charInfo.lock()) {
        float step = m_speed * dt + m_acceleration * dt * dt * 0.5f;

        if (m_targetSpeed > m_speed) {
            m_speed += m_acceleration * dt;
            if (m_speed > m_targetSpeed) {
                m_speed = m_targetSpeed;
                step = m_speed * dt;
            }
        } else if (m_targetSpeed < m_speed) {
            m_speed -= m_acceleration * dt;
            if (m_speed < m_targetSpeed) {
                m_speed = m_targetSpeed;
                step = m_speed * dt;
            }
        }
        m_distance += step;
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
    boost::shared_ptr<Mission::Mission> mission =
        MissionManager::Instance()->GetMission(Mission::Type::Hero).lock();

    if (mission && mission->IsFailed()) {
        return;
    }

    m_route = route;
    SetupPath();
    if (0.0f <= fraction && fraction <= 1.0f) {
        m_distance = fraction * m_path.GetLength();
    }
}

Controller::Controller(Task *parent, boost::shared_ptr<PathObject> object) : Task(parent) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_BK_TANK_CONTROLLER, CharInfo::CATEGORY_GADGET);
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

void Controller::Update(float dt) {
    m_waitTime -= dt;
    if (m_waitTime < 0.0f) {
        m_waitTime = 0.0f;
    }

    if (g_gameState.currentStage.IsStopped()) {
        return;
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

            m_pathControl->Update(dt, charInfo);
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

            pathEnded = m_pathControl->Update(dt, charInfo);
        }
        m_object->UpdateModelMatrix();
        m_object->Update(dt);

        if (pathEnded && !m_pathControl->NextRoute()) {
            boost::shared_ptr<Mission::Mission> mission =
                MissionManager::Instance()->GetMission(Mission::Type::Hero).lock();

            if (mission) {
                mission->Fail();
            }
            m_state = STATE_DONE;
        }

        if (m_object->IsFinished()) {
            m_state = STATE_FINISHED;
        }
        break;
    }
    case STATE_FINISHED:
        if (m_object) {
            m_object->Update(dt);
        }
        {
            boost::shared_ptr<Mission::Mission> mission =
                MissionManager::Instance()->GetMission(Mission::Type::Hero).lock();

            if (mission) {
                mission->AddCount(1, Mission::Counter::Success);
            }
            m_state = STATE_DONE;
        }
        break;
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
                s_routes[route].selectedPath =
                    s_routes[route].selectedPath == RailRoute::PATH_SWITCHED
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
                float time = accelerate->m_acceleration.z;

                /* Matching workaround: the original reloads the path after setting the target
                 * speed, then uses it for both branches. Reading m_pathControl throughout adds
                 * two loads. Revisit if the original speed adjustment method is identified. */
                PathControl &path = *m_pathControl;
                if (time <= 0.0f) {
                    path.m_speed = path.m_targetSpeed;
                    path.m_acceleration = 0.0f;
                } else {
                    path.m_acceleration = (path.m_targetSpeed - path.m_speed) / time;
                }
            }
            m_flags.Reset(FLAG_STOPPED);
        }
        break;
    }
    case CharCommand::TYPE_SET_POSITION: {
        boost::shared_ptr<Mission::Mission> mission =
            MissionManager::Instance()->GetMission(Mission::Type::Hero).lock();

        if (mission && mission->IsFailed()) {
            return;
        }

        SetPositionCommand *setPosition = dynamic_cast<SetPositionCommand *>(&command);

        if (setPosition) {
            int route = static_cast<int>(setPosition->m_position.x);
            float fraction = setPosition->m_position.y;

            if (m_pathControl) {
                m_pathControl->m_targetSpeed = 150.0f;
                m_pathControl->m_speed = 150.0f;
                m_pathControl->m_acceleration = 0.0f;

                if (m_pathControl->m_route <= route) {
                    m_pathControl->SetRoute(route, fraction);
                } else {
                    route = m_pathControl->m_route;
                    if (route >= ROUTE_COUNT) {
                        route = ROUTE_COUNT - 1;
                        if (m_state == STATE_DONE) {
                            m_state = STATE_MOVING;
                        }
                    }
                    m_pathControl->SetRoute(route, 0.0f);
                }
            }
            m_flags.Reset(FLAG_STOPPED);
        }
        break;
    }
    }
}

} // namespace BKTankController
