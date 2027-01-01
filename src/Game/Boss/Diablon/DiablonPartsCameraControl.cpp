/* The original file name and both class names are preserved in RTTI. Method and member names,
 * parameter reference spellings and state type are inferred. */
#include "Game/Boss/Diablon/DiablonPartsCameraControl.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Boss/Diablon/Diablon.h"
#include "Game/Boss/LamborghiniCamera.h"
#include "Game/Math/MinMax.h"
#include "Game/System/Task.h"
#include "Game/Common/TaskManager.h"

namespace {

class UpdateTask : public Task {
  public:
    UpdateTask(UpdateTask **owner, Boss::Camera::Lamborghini *camera);
    virtual ~UpdateTask();
    virtual void Update(float dt);

    /* Lets go of the camera and the owner, which are about to be destroyed.
     * Matching workaround: an inferred inline function (name inferred), of which no copy is known.
     * CameraControl's destructor loads its pointer to the task once for these two stores and again
     * for Finish: at USA (GUPE8P) 0x803228FC and 0x80322914, in the PS2 release (SLUS-21261) at
     * 0x62D2B8 and 0x62D2CC, and in the North American Xbox release at 0x10B870 and 0x10B885. With
     * the stores written out there, 21 of its 40 words differ when each goes through m_task, and 19
     * when a local pointer serves the stores and Finish. Revisit when a release with a copy turns
     * up. */
    void Detach() {
        m_camera = 0;
        m_owner = 0;
    }

    /* The owner slot is cleared when the task is destroyed; camera is borrowed. */
    /* 0x28 */ UpdateTask **m_owner;
    /* 0x2C */ Boss::Camera::Lamborghini *m_camera;

  private:
    /* A copy would retain the original owner's backpointer and task-tree links. */
    UpdateTask(const UpdateTask &);
    UpdateTask &operator=(const UpdateTask &);
};
CHECK_SIZEOF(UpdateTask, 0x30);

} // namespace

namespace Boss {
namespace Diablon {
namespace Parts {

class CameraControl : public PartsBase {
  public:
    CameraControl(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon);
    virtual ~CameraControl();
    virtual void Update(float dt);
    virtual void OnAction(const Action &action);

    /* 0x24 */ s32 m_state;
    /* 0x28 */ Camera::Lamborghini *m_camera;
    /* The original constructor leaves this slot unwritten. UpdateTask installs itself here
     * when created, and clears the slot on destruction. */
    /* 0x2C */ UpdateTask *m_task;

  private:
    /* A copy would share the owned camera and the task's owner slot. */
    CameraControl(const CameraControl &);
    CameraControl &operator=(const CameraControl &);
};
CHECK_SIZEOF_GC(CameraControl, 0x30);
CHECK_SIZEOF_PS2(CameraControl, 0x2C);

} // namespace Parts
} // namespace Diablon
} // namespace Boss

namespace {

UpdateTask::UpdateTask(UpdateTask **owner, Boss::Camera::Lamborghini *camera)
    : Task(TaskManager::Instance()->GetTaskRoot(TaskRoot::PostManager)), m_owner(owner),
      m_camera(camera) {
    m_name = "LamborghiniUpdate";
    if (m_owner) {
        *m_owner = this;
    }
}

UpdateTask::~UpdateTask() {
    if (m_owner) {
        *m_owner = 0;
    }
}

void UpdateTask::Update(float dt) {
    if (m_camera) {
        m_camera->Update(dt);
    }
}

} // namespace

namespace Boss {
namespace Diablon {
namespace Parts {

CameraControl::CameraControl(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon)
    : PartsBase(parent, "CameraControl", diablon), m_camera(0) {
    m_state = 0;
    //! @bug The destructor reads m_task even if Update never found a live target.
#ifndef SHADOW_MATCHING
    m_task = 0;
#endif
}

CameraControl::~CameraControl() {
    if (m_camera) {
        m_camera->Stop();
        delete m_camera;
    }
    if (m_task) {
        m_task->Detach();
        m_task->Finish();
    }
}

void CameraControl::Update(float dt) {
    switch (m_state) {
    case 0:
        if (!m_diablon->m_target.expired()) {
            m_camera = new Camera::Lamborghini(m_diablon->m_target, m_diablon);
            new UpdateTask(&m_task, m_camera);
            m_camera->SetFirstOffset(Vector3(0.0f, 5.0f, 0.0f));
            m_camera->SetFirstLimits(Vector2(10.0f, 20.0f));
            m_camera->SetSecondOffset(Vector3(0.0f, 40.0f, 0.0f));
            m_camera->SetSecondLimits(Vector2(60.0f, 10.0f));
            m_camera->Start(0);
            ++m_state;
        }
        break;
    }
    if (m_camera) {
        boost::shared_ptr<CharInfo> target(m_diablon->m_target.lock());
        if (target) {
            float height = (target->m_position.y - 5.0f) / 100.0f;
            height = Clamp(height, 0.0f, 1.0f);
            m_camera->SetPitchLimits(DegreesToRadians(-5.0f) + height * DegreesToRadians(-40.0f),
                                     DegreesToRadians(15.0f));
        }
    }
}

void CameraControl::OnAction(const Action &action) {
    switch (action.m_type) {
    case Action::TYPE_EVENT_INTRO:
        break;
    case Action::TYPE_EVENT_TO_UNDER:
        if (m_camera) {
            m_camera->SetSecondOffset(Vector3(0.0f, 10.0f, 0.0f));
            m_camera->SetSecondLimits(Vector2(80.0f, 10.0f));
        }
        break;
    case Action::TYPE_EVENT_DEFEAT:
        break;
    }
}

PartsBase *CreateCameraControl(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon) {
    return new CameraControl(parent, diablon);
}

} // namespace Parts
} // namespace Diablon
} // namespace Boss
