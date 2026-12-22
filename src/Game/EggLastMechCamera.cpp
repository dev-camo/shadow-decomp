/* EggLastMech::EggLastMechCamera and EggLastMech::CameraTask (class names from RTTI): the camera of
 * the EggLastMech boss. File name, method and member names are inferred. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/EggLastMechCamera.h"
#include "Game/EggLastMech.h"
#include "Game/ExternalCameraRequest.h"
#include "Game/LamborghiniCamera.h"
#include "Game/Player.h"
#include "Game/Task.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkResource_80012700.h"
#include "Game/fn_8005AE20.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include "boost/bind.hpp"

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
static Fn8040Vector3 s_firstOffset = Fn8040Vector3(0.0f, 5.0f, 0.0f);
static Fn8040Vector2 s_firstLimits = Fn8040Vector2(fn_8005AE20(1.0f), fn_8005AE20(2.0f));
static Fn8040Vector3 s_secondOffset = Fn8040Vector3(0.0f, 40.0f, 0.0f);
static Fn8040Vector2 s_secondLimits = Fn8040Vector2(fn_8005AE20(6.0f), fn_8005AE20(1.0f));

CameraTask::CameraTask(EggLastMechCamera *camera)
    : Task(UnkTaskManager_8001C4F8::Instance()->GetLayer(15)), m_owner(0), m_camera(camera) {
    m_name = "EggLastMechCameraTask";
}

CameraTask::~CameraTask() {
    if (m_owner != 0 && *m_owner == this) {
        *m_owner = 0;
    }
}

void CameraTask::Detach() {
    m_owner = 0;
    m_camera = 0;
    Finish();
}

void CameraTask::Update(float dt) {
    if (m_camera != 0) {
        m_camera->fn_803129C4(dt);
    }
}

EggLastMechCamera::EggLastMechCamera(EggLastMech *mech)
    : m_mech(mech), m_camera(0), m_motion(0), m_finished(true), m_stopped(false),
      field_0x5A(false) {
    m_camera = new Boss::Camera::Lamborghini(mech->fn_802FB1B8(), mech->fn_802FB430());
    if (m_camera != 0) {
        m_camera->SetFirstOffset(s_firstOffset);
        m_camera->SetFirstLimits(s_firstLimits);
        m_camera->SetSecondOffset(s_secondOffset);
        m_camera->SetSecondLimits(s_secondLimits);
    }
    m_camera->Start(0);

    if (lbl_8057D6A0.field_0xA8.field_0x4 == 40) {
        m_stopDistanceSquared = 62500.0f;
    } else {
        m_stopDistanceSquared = 90000.0f;
    }

    CameraTask *task = new CameraTask(this);
    if (task != 0) {
        task->m_owner = &m_task;
        *task->m_owner = task;
    }
}

EggLastMechCamera::~EggLastMechCamera() {
    if (m_task != 0) {
        m_task->Detach();
        m_task = 0;
    }
    fn_80312814();
    if (m_camera != 0) {
        m_camera->Stop();
        delete m_camera;
        m_camera = 0;
    }
}

void EggLastMechCamera::fn_8031309C(int id, const Fn8040Vector3 &position,
                                    const UnkRotation3 &rotation) {
    m_motion = static_cast<UnkCameraMotion_80012510 *>(
        UnkResourceManager_800122D4::Instance()->GetChunk(RESOURCE_BOSS, id));
    if (m_motion != 0) {
        m_cameraMode = fn_80009704(0, 0);
        if (m_cameraMode.get() != 0) {
            m_cameraMode->field_0xAC =
                CameraSwitchCallback(boost::bind(&EggLastMechCamera::OnSwitch, this, _1));
            m_cameraMode->m_callback =
                CameraUpdateCallback(boost::bind(&EggLastMechCamera::OnUpdate, this, _1));
        }
        m_time = m_motion->field_0x4;
        m_request = fn_801CED24(m_cameraMode, 0, 0, 0, 0, 0, 1);
        m_matrix = fn_8040B034(position);
        fn_8040B848(&m_matrix, rotation.y);
        fn_8040B884(&m_matrix, rotation.x);
        fn_8040B80C(&m_matrix, rotation.z);
        m_finished = false;
    }
}

void EggLastMechCamera::fn_803129C4(float dt) {
    if (field_0x5A) {
        return;
    }
    if (m_motion != 0 && !m_finished) {
        float speed = 60.0f * dt;
        m_finished = fn_80011B7C(m_motion, &m_time, &speed) != 0;
        return;
    }
    if (fn_80312888()) {
        if (!m_stopped) {
            m_stopped = true;
            m_camera->Stop();
        }
    } else if (m_stopped) {
        m_stopped = false;
        static UnkCameraParams_8000B31C s_restartParams(1.0f);
        m_camera->Start(&s_restartParams);
    }
    m_camera->Update(dt);
}

bool EggLastMechCamera::fn_80312888() {
    if (!m_mech->fn_802FB1B8().expired()) {
        boost::shared_ptr<CharInfo> player = m_mech->fn_802FB1B8().lock();
        Fn8040Vector3 position(player->m_position);
        position.y = 0.0f;
        if (!m_stopped) {
            if (fn_8040CF2C(position) < m_stopDistanceSquared) {
                return true;
            }
            return false;
        }
        if (fn_8040CF2C(position) > m_stopDistanceSquared && fn_800B7AD0(player)) {
            return false;
        }
        return true;
    }
    return true;
}

void EggLastMechCamera::fn_80312814() {
    if (!m_request.expired()) {
        fn_801CEAD4(m_request);
        m_stopped = true;
        m_camera->Stop();
        if (!fn_80312888()) {
            m_stopped = false;
            m_camera->Start(0);
        }
    }
}

bool EggLastMechCamera::fn_8031280C() {
    return m_finished;
}

float EggLastMechCamera::fn_803127CC() {
    if (m_motion != 0 && !m_finished) {
        float remaining = m_motion->field_0x8 - m_time;
        if (remaining < 0.0f) {
            remaining = 0.0f;
        }
        return remaining;
    }
    return 0.0f;
}

void EggLastMechCamera::OnSwitch(SonicteamUSA::System::Camera::CameraModeUser::SwitchEventArgs &) {
    fn_803126EC();
}

void EggLastMechCamera::OnUpdate(SonicteamUSA::System::Camera::CameraModeUser::UpdateEventArgs &) {
    fn_803126EC();
}

void EggLastMechCamera::fn_803126EC() {
    if (m_motion != 0) {
        fn_8000FBFC(m_cameraMode, m_motion, &m_matrix, m_time);
    }
}

} // namespace EggLastMech
