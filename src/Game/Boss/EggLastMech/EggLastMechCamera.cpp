/* EggLastMech::EggLastMechCamera and EggLastMech::CameraTask (class names from RTTI): the camera of
 * the EggLastMech boss. File name, method and member names are inferred. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Boss/EggLastMech/EggLastMechCamera.h"
#include "Game/Camera/KeyFrameCamera.h"
#include "Game/Boss/EggLastMech/EggLastMech.h"
#include "Game/Camera/StageCameraSystem.h"
#include "Game/Camera/CameraRequest.h"
#include "Game/Camera/PJSCameraIds.h"
#include "Game/Motion/KeyFrameMotion.h"
#include "Game/Boss/LamborghiniCamera.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Player/PlayerUtility.h"
#include "Game/System/Task.h"
#include "Game/GameState/GameState.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Common/TaskManager.h"
#include "boost/bind.hpp"

using PJSCamera::CreateExternalCameraRequest;
using PJSCamera::ReleaseExternalCameraRequest;
using SonicteamUSA::System::Camera::CameraAdjustParam;
using SonicteamUSA::System::Camera::CameraRequest;
using SonicteamUSA::System::Camera::CreateCameraModeUser;

namespace EggLastMech {

/* EggLastMech::CameraTask (class name from RTTI): the task that updates an EggLastMechCamera every
 * frame. */
class CameraTask : public Task {
  public:
    explicit CameraTask(EggLastMechCamera *camera);
    virtual ~CameraTask();
    virtual void Update(float dt);

    /* Clears both links and finishes the task: the camera calls it from its destructor. */
    void Detach();

    /* The camera's slot that holds this task (cleared when the task is destroyed). */
    /* 0x28 */ CameraTask **m_owner;
    /* 0x2C */ EggLastMechCamera *m_camera;

  private:
    /* A copy would keep the owner's slot and the camera. */
    CameraTask(const CameraTask &);
    CameraTask &operator=(const CameraTask &);
};
CHECK_SIZEOF(CameraTask, 0x30);

/* The offsets and limits of the Lamborghini camera's two targets (names inferred). */
static const Vector3 s_firstOffset = Vector3(0.0f, MetersToUnits(0.5f), 0.0f);
static const Vector2 s_firstLimits = Vector2(MetersToUnits(1.0f), MetersToUnits(2.0f));
static const Vector3 s_secondOffset = Vector3(0.0f, MetersToUnits(4.0f), 0.0f);
static const Vector2 s_secondLimits = Vector2(MetersToUnits(6.0f), MetersToUnits(1.0f));

CameraTask::CameraTask(EggLastMechCamera *camera)
    : Task(TaskManager::Instance()->GetTaskRoot(TaskRoot::PostManager)), m_owner(0),
      m_camera(camera) {
    m_name = "EggLastMechCameraTask";
}

CameraTask::~CameraTask() {
    if (m_owner && *m_owner == this) {
        *m_owner = 0;
    }
}

void CameraTask::Detach() {
    m_owner = 0;
    m_camera = 0;
    Finish();
}

void CameraTask::Update(float dt) {
    if (m_camera) {
        m_camera->Update(dt);
    }
}

EggLastMechCamera::EggLastMechCamera(EggLastMech *mech)
    : m_mech(mech), m_camera(0), m_motion(0), m_finished(true), m_stopped(false),
      m_updateDisabled(false) {
    m_camera = new Boss::Camera::Lamborghini(mech->GetPlayer(), mech->GetWeakSelf());
    if (m_camera) {
        m_camera->SetFirstOffset(s_firstOffset);
        m_camera->SetFirstLimits(s_firstLimits);
        m_camera->SetSecondOffset(s_secondOffset);
        m_camera->SetSecondLimits(s_secondLimits);
    }
    m_camera->Start(0);

    if (g_gameState.currentStage.stage == Stage::BossEggmanRobbo_0615) {
        m_stopDistanceSquared = 62500.0f;
    } else {
        m_stopDistanceSquared = 90000.0f;
    }

    CameraTask *task = new CameraTask(this);
    if (task) {
        task->m_owner = &m_task;
        *task->m_owner = task;
    }
}

EggLastMechCamera::~EggLastMechCamera() {
    if (m_task) {
        m_task->Detach();
        m_task = 0;
    }
    EndMotion();
    if (m_camera) {
        m_camera->Stop();
        delete m_camera;
        m_camera = 0;
    }
}

void EggLastMechCamera::PlayMotion(int id, const Vector3 &position, const Angle3 &rotation) {
    m_motion = ResourceManager::Instance()->GetCameraMotion(RESOURCE_BOSS, id);
    if (m_motion) {
        m_cameraMode = CreateCameraModeUser(0, 0);
        if (m_cameraMode) {
            m_cameraMode->m_switchOnCallback =
                CameraSwitchCallback(boost::bind(&EggLastMechCamera::OnSwitchOn, this, _1));
            m_cameraMode->m_updateCallback =
                CameraUpdateCallback(boost::bind(&EggLastMechCamera::OnUpdate, this, _1));
        }
        m_frame = m_motion->startFrame;
        m_request = CreateExternalCameraRequest(m_cameraMode, 0, PJSCamera::Adjust::None, 0,
                                                PJSCamera::Adjust::None, 0,
                                                CameraRequest::FLAG_RESET_START);
        m_matrix = Matrix34::Translation(position);
        m_matrix.RotateY(rotation.y);
        m_matrix.RotateX(rotation.x);
        m_matrix.RotateZ(rotation.z);
        m_finished = false;
    }
}

void EggLastMechCamera::Update(float dt) {
    if (m_updateDisabled) {
        return;
    }
    if (m_motion && !m_finished) {
        float speed = 60.0f * dt;
        m_finished = AdvanceMotionFrame(m_motion, &m_frame, &speed) != 0;
        return;
    }
    if (ShouldStopFollowCamera()) {
        if (!m_stopped) {
            m_stopped = true;
            m_camera->Stop();
        }
    } else if (m_stopped) {
        m_stopped = false;
        static const CameraAdjustParam s_restartParams(1.0f);
        m_camera->Start(&s_restartParams);
    }
    m_camera->Update(dt);
}

bool EggLastMechCamera::ShouldStopFollowCamera() {
    if (!m_mech->GetPlayer().expired()) {
        boost::shared_ptr<CharInfo> player = m_mech->GetPlayer().lock();
        Vector3 position(player->m_position);
        position.y = 0.0f;
        if (!m_stopped) {
            if (position.LengthSquared() < m_stopDistanceSquared) {
                return true;
            }
            return false;
        }
        if (position.LengthSquared() > m_stopDistanceSquared && IsPlayerOnGround(player)) {
            return false;
        }
        return true;
    }
    return true;
}

void EggLastMechCamera::EndMotion() {
    if (!m_request.expired()) {
        ReleaseExternalCameraRequest(m_request);
        m_stopped = true;
        m_camera->Stop();
        if (!ShouldStopFollowCamera()) {
            m_stopped = false;
            m_camera->Start(0);
        }
    }
}

bool EggLastMechCamera::IsMotionFinished() {
    return m_finished;
}

float EggLastMechCamera::GetRemainingTime() {
    if (m_motion && !m_finished) {
        float remaining = m_motion->endFrame - m_frame;
        if (remaining < 0.0f) {
            remaining = 0.0f;
        }
        return remaining;
    }
    return 0.0f;
}

void EggLastMechCamera::OnSwitchOn(
    SonicteamUSA::System::Camera::CameraModeUser::SwitchEventArgs &) {
    ApplyMotion();
}

void EggLastMechCamera::OnUpdate(SonicteamUSA::System::Camera::CameraModeUser::UpdateEventArgs &) {
    ApplyMotion();
}

void EggLastMechCamera::ApplyMotion() {
    if (m_motion) {
        ApplyCameraMotionToMode(m_cameraMode, m_motion, m_frame, &m_matrix);
    }
}

} // namespace EggLastMech
