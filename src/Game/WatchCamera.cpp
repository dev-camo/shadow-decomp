/* The WATCH CAMERA gadget: WatchCamera::SetWatchCamera with its Monitor and Sight (class names from
 * RTTI; behaviour in the class comments in the header). File name inferred from the classes.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/WatchCamera.h"
#include "Game/CharInfo.h"
#include "Game/DebugDisp.h"
#include "Game/EffectElement.h"
#include "Game/GadgetCallback.h"
#include "Game/GadgetStageData.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/AngleConversion.h"
#include "Game/MissionClearCollision.h"
#include "Game/CameraManager.h"
#include "Game/PJSCameraIds.h"
#include "Game/Bullet.h"
#include "Game/CameraScreenManager.h"
#include "Game/AudioManager.h"
#include "Game/CharaColliManager.h"
#include "Game/CollisionManager.h"
#include "Game/ResourceRequest.h"
#include "Game/MotionControl.h"
#include "Game/MotionEventId.h"
#include "Game/PlayerManager.h"
#include "Game/Random.h"
#include "Game/StageEffectId.h"
#include "Game/TaskManager.h"
#include "Game/SoundId.h"
#include "Game/StageCameraSystem.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "rw/rwcore.h"

using Effect::System::EffectElement;
using PJSCamera::CreateExternalCameraRequest;
using PJSCamera::ReleaseExternalCameraRequest;
using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Camera::CameraScreenManager;
using SonicteamUSA::System::Camera::CreateCameraModeUser;
using SonicteamUSA::System::Camera::ReleaseCameraModeUser;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::Collision::CollisionFilterRecord;
using SonicteamUSA::System::Collision::CollisionResult;

namespace WatchCamera {

/* The filter of CanSeeTarget: accepts what does not have flag 0x80000 (name inferred; what the flag
 * marks is not known). */
static bool IsSightBlocker(const CollisionFilterRecord *record) {
    return !(record->flags & 0x80000);
}

const char *SetWatchCamera::s_name = "SetWatchCamera";

SetWatchCamera::SetWatchCamera(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_WATCH_CAMERA, CharInfo::CATEGORY_GADGET);
    ReadOwner(owner);

    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "WATCHCAMERA.BIN");
    m_model->CreateModel(0, 0);
    m_model->SetupMotion(0);
    m_model->EnableMotionYMove();
    m_model->RequestMotion(0, 1);

    {
        /* Copy-initialised from a zero temporary, as in the original: the zero vector is built in
         * its own stack slot and copied into halfExtents with the vector's out-of-line copy
         * constructor (0x800091EC). */
        Vector3 halfExtents = Vector3(0.0f, 0.0f, 0.0f);

        boost::shared_ptr<CharaColliBase> probe = CharaColliManagerSingleton::Instance()->CreateBox(
            m_charInfo->m_position, halfExtents, m_charInfo->m_rotation, ROTATE_ORDER_ZXY, 0x40100,
            CULLING_GROUP_TRIGGER, 0, g_noOwner, g_zeroVector, g_zeroRotation, ROTATE_ORDER_XYZ);

        m_charCollision = CreateGadgetCharCollision(probe);
        m_charCollision->m_collisionCallback =
            GadgetColliDetectCallback(boost::bind(&SetWatchCamera::OnCollision, this, _1));
        m_charCollision->IgnoreCharType(CharInfo::CATEGORY_NPC, CharInfo::ID_PLAYER);
        UpdateProbe();
    }

    m_monitor = boost::shared_ptr<Monitor>(new Monitor());
    m_monitor->Hide();

    Vector3 sightPosition(m_params.lookPosX, m_params.lookPosY, m_params.lookPosZ);

    sightPosition += m_charInfo->m_position;
    m_sightPosition = sightPosition;
    m_sight = boost::shared_ptr<Sight>(new Sight(&m_sightPosition));
    m_sight->Hide();

    m_motion = m_model->GetMotionPlayWork(0);
    m_flags.Set(FLAG_PLAY_MOTION_SOUND);
    UpdateModelMatrix();
}

SetWatchCamera::~SetWatchCamera() {
    StopCamera();
}

void SetWatchCamera::UpdateBody(float dt) {
    m_flags.Reset(FLAG_TOUCHED);
    if (m_model.get() != 0) {
        m_model->Update(dt);
    }
    if (m_charCollision.get() != 0) {
        m_charCollision->Update(dt);
    }
    if (m_monitor.get() != 0) {
        m_monitor->Update(dt);
    }

    if (m_flags.Test(FLAG_SHOOTING)) {
        m_shotTimer -= dt;
        if (m_shotTimer <= 0.0f) {
            m_shotTimer = Shoot();
        }
    }

    if (m_sight.get() != 0) {
        m_sight->Update();
    }

    /* Stops the camera in the first update in which OnCollision, called from m_charCollision's
     * Update above, has not set FLAG_TOUCHED, but only while FLAG_CAMERA_ACTIVE is set (ReadOwner
     * clears it without stopping the camera). */
    if (!m_flags.Test(FLAG_TOUCHED) && m_flags.Test(FLAG_CAMERA_ACTIVE)) {
        StopCamera();
        if (m_model.get() != 0) {
            m_model->Show();
        }
        m_state = STATE_INACTIVE;
        m_flags.Reset(FLAG_SHOOTING);
        m_flags.Reset(FLAG_CAMERA_ACTIVE);
    }

    switch (m_state) {
    case STATE_START:
        m_state = STATE_INACTIVE;
        m_sightState = SIGHT_STATE_PICK_GOAL;
        if (m_sight.get() != 0) {
            m_sight->SetSearchEffect();
        }
        break;
    case STATE_INACTIVE:
        break;
    case STATE_SEARCHING:
        if (CanSeeTarget()) {
            m_timer = 2.0f;
            m_state = STATE_TRACKING;
            m_sightSpeed = 0.0f;
            if (m_sight.get() != 0) {
                m_sight->SetFoundEffect();
            }
        }
        WanderSight();
        break;
    case STATE_TRACKING:
        if (!CanSeeTarget()) {
            m_state = STATE_SEARCHING;
            m_sightState = SIGHT_STATE_PICK_GOAL;
            if (m_sight.get() != 0) {
                m_sight->SetSearchEffect();
            }
        } else {
            m_timer -= dt;
            if (m_timer <= 0.0f) {
                m_timer = 1.0f;
                m_state = STATE_SHOOTING;
                m_flags.Set(FLAG_SHOOTING);
            }
        }
        MoveSightToTarget();
        break;
    case STATE_SHOOTING:
        m_timer -= dt;
        if (m_timer <= 0.0f) {
            m_state = STATE_SEARCHING;
            m_sightState = SIGHT_STATE_PICK_GOAL;
            m_flags.Reset(FLAG_SHOOTING);
            if (m_sight.get() != 0) {
                m_sight->SetSearchEffect();
            }
        }
        break;
    case STATE_UNUSED_5:
        break;
    }

    UpdateModelMatrix();

    if (m_flags.Test(FLAG_PLAY_MOTION_SOUND)) {
        if (boost::shared_ptr<_stMtnPlayWork> motion = m_motion.lock()) {
            /* stMtnGetEventData copies the event's data here; its first word is a sound id. The
             * size of the buffer (8 bytes) is inferred from the stack frame. */
            u32 payload[2];

            if (stMtnGetEventData(motion.get(), 0, MOTION_EVENT_SOUND_FRAME, payload, 0) != 0) {
                AudioManager::Instance()->Play(payload[0], &m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
            }
        }
    }
}

void SetWatchCamera::UpdateDebug(float dt) {
    if (m_charCollision.get() != 0) {
        m_charCollision->DrawDebug();
    }

    Vector3 lookPosition(m_params.lookPosX, m_params.lookPosY, m_params.lookPosZ);

    lookPosition += m_charInfo->m_position;
    DrawDebugCross(lookPosition, 20.0f);
}

void SetWatchCamera::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();
    if (m_model.get() != 0) {
        m_model->UpdateMotion();
    }
    UpdateProbe();
}

void SetWatchCamera::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    m_state = STATE_START;
    m_timer = 0.0f;
    m_shotTimer = 0.0f;
    m_flags.Clear();
    m_sightSpeed = 0.0f;
    m_sightState = SIGHT_STATE_PICK_GOAL;
    m_sightVelocity.Clear();
}

void SetWatchCamera::UpdateModelMatrix() {
    if (m_model.get() != 0) {
        Matrix34 matrix;

        m_charInfo->GetMatrix(&matrix);
        m_model->SetMatrix(&matrix);
    }
}

void SetWatchCamera::UpdateProbe() {
    if (m_charCollision.get() != 0) {
        Vector3 position(m_params.posX, m_params.posY, m_params.posZ);

        position += m_charInfo->m_position;

        Angle3 rotation;

        rotation.x = DegreesToRadians(m_params.angX);
        rotation.y = DegreesToRadians(m_params.angY);
        rotation.z = DegreesToRadians(m_params.angZ);

        m_charCollision->m_probe->SetPosition(position);
        m_charCollision->m_probe->SetRotation(rotation);
        m_charCollision->m_probe->SetSize(m_params.width, m_params.height, m_params.depth, -2);
    }
}

void SetWatchCamera::OnCollision(ColliDetectArgs &args) {
    if (IsTouchedByPlayer(args)) {
        if (!m_flags.Test(FLAG_CAMERA_ACTIVE)) {
            StartCamera();
            if (m_model.get() != 0) {
                m_model->Hide();
            }
            m_state = STATE_SEARCHING;
            m_flags.Reset(FLAG_SHOOTING);
            m_flags.Set(FLAG_CAMERA_ACTIVE);
        }
        m_flags.Set(FLAG_TOUCHED);
    }
}

void SetWatchCamera::StartCamera() {
    m_cameraMode = CreateCameraModeUser(0, 0);
    m_cameraMode->m_updateCallback =
        CameraUpdateCallback(boost::bind(&SetWatchCamera::OnCameraUpdate, this, _1));
    m_cameraRequest = CreateExternalCameraRequest(m_cameraMode, 0, PJSCamera::Adjust::None, 0,
                                                  PJSCamera::Adjust::None, 0, 0);

    if (m_monitor.get() != 0) {
        m_monitor->Show();
    }
    if (m_sight.get() != 0) {
        m_sight->Show();
    }
}

void SetWatchCamera::StopCamera() {
    ReleaseExternalCameraRequest(m_cameraRequest);
    if (m_cameraMode.get() != 0) {
        ReleaseCameraModeUser(m_cameraMode);
    }
    if (m_monitor.get() != 0) {
        m_monitor->Hide();
    }
    if (m_sight.get() != 0) {
        m_sight->Hide();
    }
}

void SetWatchCamera::OnCameraUpdate(CameraUpdateEventArgs &args) {
    if (m_cameraMode.get() != 0) {
        m_cameraMode->SetEye(m_charInfo->m_position);

        Vector3 lookPosition(m_params.lookPosX, m_params.lookPosY, m_params.lookPosZ);

        lookPosition += m_charInfo->m_position;
        m_cameraMode->SetLook(lookPosition);
    }
}

bool SetWatchCamera::CanSeeTarget() {
    bool visible = true;
    boost::weak_ptr<CharInfo> target = PlayerManager::Instance()->GetPlayer(g_player1Id);

    if (boost::shared_ptr<CharInfo> targetInfo = target.lock()) {
        Vector3 start = m_charInfo->m_position;
        Vector3 end = targetInfo->m_position;
        m_targetPosition = targetInfo->m_position;

        Line segment(start, end);
        CollisionResult *result = CollisionManagerSingleton::Instance()->FindNearestHit(
            &segment, COLLISION_QUERY_ALL, CULLING_GROUP_CAMERA, IsSightBlocker, 0);

        if (result != 0) {
            if (result->GetDetail() != 0) {
                visible = false;
            }
            delete result;
        }
    }
    return visible;
}

float SetWatchCamera::Shoot() {
    Vector3 position = m_charInfo->m_position;
    position.y += -20.0f;

    Vector3 direction = m_sight->m_position - position;
    direction.Normalize();

    Weapon::Bullet::BulletParam params(boost::weak_ptr<CharInfo>(m_charInfo),
                                       Weapon::Bullet::Side::Enemy, position, direction,
                                       Vector3(0.0f, 0.0f, 0.0f));

    Weapon::Bullet::Create(Weapon::Kind::GunBattery, params);
    AudioManager::Instance()->Play(SE_Z8064_MONITORCAMERA3, 0, 0);
    return 1.0f / 12.0f;
}

void SetWatchCamera::WanderSight() {
    switch (m_sightState) {
    case SIGHT_STATE_PICK_GOAL: {
        boost::weak_ptr<CharInfo> center = PlayerManager::Instance()->GetPlayerByUser(0);
        /* Uninitialised when there is no such character info (original behaviour). */
        Vector3 centerPosition;

        if (!center.expired()) {
            if (boost::shared_ptr<CharInfo> centerInfo = center.lock()) {
                centerPosition = centerInfo->m_position;
            }
        }

        /* The full turn and the largest distance, scaled by random fractions. */
        float yaw = 360.0f;
        float distance = 60.0f;

        yaw *= RandomFloatInclusive();
        distance *= RandomFloatInclusive();

        Vector3 offset(0.0f, 0.0f, distance);
        Matrix34 rotation;

        rotation.SetIdentity();
        rotation.RotateY(DegreesToRadians(yaw));
        offset = rotation * offset;
        m_sightGoal = centerPosition + offset;
        m_sightVelocity = m_sightGoal - m_sightPosition;
        m_sightVelocity = m_sightVelocity.Normalized();
        m_sightVelocity *= 0.8f;
        m_sightState = SIGHT_STATE_MOVE_TO_GOAL;
        break;
    }
    case SIGHT_STATE_MOVE_TO_GOAL: {
        m_sightPosition += m_sightVelocity;
        const Vector3 &difference = m_sightPosition - m_sightGoal;
        if (difference.Length() <= 5.0f) {
            m_sightState = SIGHT_STATE_PICK_GOAL;
        }
        break;
    }
    }

    if (m_sight.get() != 0) {
        m_sight->SetPosition(&m_sightPosition);
    }
}

void Sight::SetPosition(const Vector3 *position) {
    m_position = *position;
}

void SetWatchCamera::MoveSightToTarget() {
    if (m_sight.get() != 0) {
        Vector3 direction = m_targetPosition - m_sightPosition;
        m_sightSpeed += 0.02f;
        if (m_sightSpeed > 1.0f) {
            m_sightSpeed = 1.0f;
        }
        m_sightPosition += direction * m_sightSpeed;
        m_sight->SetPosition(&m_sightPosition);
    }
}

Monitor::Monitor() {
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "WATCHCAMERA.BIN");
    m_model->CreateModel(1, 0);
}

Monitor::~Monitor() {}

void Monitor::Update(float dt) {
    if (m_model.get() != 0) {
        float distance = 1.1f;
        Matrix34 matrix;
        Vector3 matrixPosition;

        matrix = CameraManager::Instance()->GetMatrix(0);
        GetTranslation(&matrixPosition, &matrix);
        Vector3 direction = CameraManager::Instance()->GetLook(0) - matrixPosition;
        direction.Normalize();
        direction *= distance;
        const Vector3 &modelPosition = matrixPosition + direction;
        SetTranslation(&matrix, modelPosition);

        RwCamera *camera = CameraScreenManager::Instance()->m_camera;

        matrix.Scale(2.0f * (camera->viewWindow.x * distance),
                     2.0f * (camera->viewWindow.y * distance), 1.0f);
        m_model->SetMatrix(&matrix);
    }
}

void Monitor::Hide() {
    if (m_model.get() != 0) {
        m_model->Hide();
    }
}

void Monitor::Show() {
    if (m_model.get() != 0) {
        m_model->Show();
    }
}

Sight::Sight(const Vector3 *position) {
    m_position = *position;

    Vector3 up(0.0f, 1.0f, 0.0f);

    m_effect = PlayStageEffect(position, &up, STAGE_EFFECT_TARGET_1);
    if (boost::shared_ptr<EffectElement> effect = m_effect.lock()) {
        effect->SetTranslationSource(&m_position);
    }
}

Sight::~Sight() {
    if (boost::shared_ptr<EffectElement> effect = m_effect.lock()) {
        effect->ClearFlags(Effect::System::ELEMENT_ACTIVE);
    }
    m_effect.reset();
}

void Sight::Hide() {
    if (boost::shared_ptr<EffectElement> effect = m_effect.lock()) {
        effect->SetFlags(Effect::System::ELEMENT_HIDDEN);
    }
    m_flags.Set(FLAG_HIDDEN);
}

void Sight::Show() {
    if (boost::shared_ptr<EffectElement> effect = m_effect.lock()) {
        effect->ClearFlags(Effect::System::ELEMENT_HIDDEN);
    }
    m_flags.Reset(FLAG_HIDDEN);
}

void Sight::SetFoundEffect() {
    SetEffect(STAGE_EFFECT_TARGET_2);
    if (m_flags.Test(FLAG_HIDDEN)) {
        Hide();
    }
}

void Sight::SetSearchEffect() {
    SetEffect(STAGE_EFFECT_TARGET_1);
    if (m_flags.Test(FLAG_HIDDEN)) {
        Hide();
    }
}

void Sight::SetEffect(int id) {
    if (boost::shared_ptr<EffectElement> effect = m_effect.lock()) {
        effect->ClearFlags(Effect::System::ELEMENT_ACTIVE);
    }
    m_effect.reset();

    Vector3 up(0.0f, 1.0f, 0.0f);

    m_effect = PlayStageEffect(&m_position, &up, id);
    if (boost::shared_ptr<EffectElement> effect = m_effect.lock()) {
        effect->SetTranslationSource(&m_position);
    }
}

} // namespace WatchCamera

void WatchCamera::SetWatchCamera::Initialize() {
    RequestResource("WATCHCAMERA.BIN", REQUEST_BIN);
}

void WatchCamera::SetWatchCamera::Finalize() {}

void WatchCamera::SetWatchCamera::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy);

    new SetWatchCamera(parent, owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "posX", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "posY", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "posZ", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "angX", 0, 0, 0, 0.0f, 0.0f, 360.0f, GetParamName, 0},
    {PARAM_SINGLE, "angY", 0, 0, 0, 0.0f, 0.0f, 360.0f, GetParamName, 0},
    {PARAM_SINGLE, "angZ", 0, 0, 0, 0.0f, 0.0f, 360.0f, GetParamName, 0},
    {PARAM_SINGLE, "width", 0, 0, 0, 10.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "height", 0, 0, 0, 10.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "depth", 0, 0, 0, 10.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "lookPosX", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "lookPosY", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "lookPosZ", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "lookAngX", 0, 0, 0, 0.0f, 0.0f, 360.0f, GetParamName, 0},
    {PARAM_SINGLE, "lookAngY", 0, 0, 0, 0.0f, 0.0f, 360.0f, GetParamName, 0},
    {PARAM_SINGLE, "lookAngZ", 0, 0, 0, 0.0f, 0.0f, 360.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_watchCameraGadgetTypeInfo = {
    "WATCH CAMERA",
    WatchCamera::SetWatchCamera::Initialize,
    WatchCamera::SetWatchCamera::Finalize,
    WatchCamera::SetWatchCamera::Create,
    0,
    0,
    0x1770,
    1,
    0,
    10,
    s_paramInfo,
};
