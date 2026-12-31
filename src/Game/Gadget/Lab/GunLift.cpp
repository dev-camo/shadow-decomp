/* The GunLift vehicle (class described in GunLift.h). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The callbacks it hands to the attack objects and to the camera mode are boost::function objects
 * built with boost::bind(&GunLift::method, this, _1); their manager, invoker and copy functions
 * come from the boost headers. The blocks around locked pointers end where the original destroys
 * them. */
/* GadgetTypeInfo.h comes before GunLift.h: the RTTI data of TNumEdit.h, which it includes, stands
 * before that of CharaColliBase.h at the start of the unit's .data. */
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Gadget/GadgetCommonData.h"
#include "Game/Gadget/Lab/GunLift.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Math/MinMax.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Weapon/Bullet/Bullet.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Weapon/Bullet/BulletHit.h"
#include "Game/Camera/CameraRequest.h"
#include "Game/Camera/PJSCameraIds.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Stage/StageGadgetFile.h"
#include "Game/Vehicle/Vehicle.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Motion/MotionEventId.h"
#include "Game/Math/NearZero.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Sound/SoundId.h"
#include "Game/Camera/StageCameraSystem.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using Effect::System::EffectElement;
using PJSCamera::CreateExternalCameraRequest;
using PJSCamera::ReleaseExternalCameraRequest;
using SonicteamUSA::System::Camera::CameraRequest;
using SonicteamUSA::System::Camera::CreateCameraModeUser;
using SonicteamUSA::System::Camera::ReleaseCameraModeUser;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;

static const char *s_expressName = "GunLiftExpress";
static const char *s_localName = "GunLiftLocal";

/* Points in the gun's space (names inferred): Update starts the shots at the first, and
 * OnCameraUpdate places the camera at the second and aims it at the first moved by (0, 1, 0) turned
 * by the gun's rotation. */
static const Vector3 s_muzzleOffset(0.0f, 2.92f, -55.491f);
static const Vector3 s_cameraOffset(0.0f, 13.039f, 0.3f);

/* The speeds of the two types (names inferred, see GunLiftSpeeds). */
static const float s_expressMaxSpeed = 400.0f;
static const float s_expressAcceleration = 200.0f;
static const float s_expressCruiseSpeed = 100.0f;
static const float s_expressCruiseAcceleration = 50.0f;
static const float s_localMaxSpeed = 200.0f;
static const float s_localAcceleration = 100.0f;
static const float s_localCruiseSpeed = 50.0f;
static const float s_localCruiseAcceleration = 50.0f;

/* Indexed by GunLift::Type. */
static const Vehicle::GunLiftSpeeds s_speeds[2] = {
    {&s_expressMaxSpeed, &s_expressAcceleration, &s_expressCruiseSpeed,
     &s_expressCruiseAcceleration},
    {&s_localMaxSpeed, &s_localAcceleration, &s_localCruiseSpeed, &s_localCruiseAcceleration},
};

namespace Vehicle {

GunLift::GunLift(Type type, Kind::Id vehicleKind)
    : TVehicleBase(vehicleKind), m_type(type), m_speeds(&s_speeds[type]) {
    /* The base constructor has set the same category, and m_rotateOrder to 2; the original sets the
     * category again and replaces the 2 with 1. */
    m_category = CATEGORY_VEHICLE;
    m_rotateOrder = ROTATE_ORDER_YXZ;
}

GunLift::~GunLift() {
    {
        boost::shared_ptr<EffectElement> effect = m_effect.lock();

        if (effect) {
            effect->Deactivate();
        }
    }
    m_effect.reset();

    if (!m_cameraRequest.expired()) {
        ReleaseExternalCameraRequest(m_cameraRequest);
    }
    ReleaseCameraModeUser(m_camera);

    m_moveSound.Stop();
    m_accelerateSound.Stop();
}

void GunLift::OnStart() {
    m_gunPitch = m_turretYaw = m_speed = m_shotTimer = 0.0f;
    m_liftFlags.Clear();
    SetHealth(1.0f);

    m_liftInfo = CreateGadgetCharInfo(CharInfo::ID_GUN_LIFT, CharInfo::CATEGORY_GADGET);
    m_liftInfo->m_rotateOrder = ROTATE_ORDER_YXZ;
    m_turretInfo = CreateGadgetCharInfo(CharInfo::ID_GUN_LIFT, CharInfo::CATEGORY_GADGET);
    m_turretInfo->m_rotateOrder = ROTATE_ORDER_YXZ;
    m_gunInfo = CreateGadgetCharInfo(CharInfo::ID_GUN_LIFT, CharInfo::CATEGORY_GADGET);
    m_gunInfo->m_rotateOrder = ROTATE_ORDER_ZXY;

    m_liftModel = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "GUNLIFT.BIN");
    m_liftModel->CreateModel(0, 0);
    m_liftModel->EnableCollisionSetting(0, boost::weak_ptr<CharInfo>(m_liftInfo));

    m_turretModel = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "GUNLIFT.BIN");
    m_turretModel->CreateModel(1, 0);
    m_turretModel->EnableCollisionSetting(1, boost::weak_ptr<CharInfo>(GetSelf()));

    m_gunModel = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "GUNLIFT.BIN");
    m_gunModel->CreateModel(2, 0);
    m_gunModel->EnableCollisionSetting(2, boost::weak_ptr<CharInfo>(m_gunInfo));

    void *collision = ResourceManager::Instance()->GetData(
        RESOURCE_STAGE_GADGET, StageGadgetFile::STG0504_A20504GUNLIFT_RIDE_CCL);

    CreateRideColli(collision);

    {
        boost::shared_ptr<CharaColliAttack> attack = m_turretModel->CreateAttack(1).lock();

        if (attack) {
            attack->SetDamageCallback(ATTACK_LEVEL_1,
                                      AttackCallback(boost::bind(&GunLift::OnDamage, this, _1)));
            attack->m_damageEnabled = false;
        }
    }

    {
        boost::shared_ptr<CharaColliAttack> attack = m_gunModel->CreateAttack(2).lock();

        if (attack) {
            attack->SetDamageCallback(ATTACK_LEVEL_1,
                                      AttackCallback(boost::bind(&GunLift::OnDamage, this, _1)));
            attack->m_damageEnabled = false;
        }
    }

    m_liftParticleCtrl = CreateGadgetParticleCtrl();
    {
        WeakGadgetParticleCtrl weakParticleCtrl;
        weakParticleCtrl.ptr = m_liftParticleCtrl;
        m_liftModel->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
    }

    m_turretParticleCtrl = CreateGadgetParticleCtrl();
    {
        WeakGadgetParticleCtrl weakParticleCtrl;
        weakParticleCtrl.ptr = m_turretParticleCtrl;
        m_turretModel->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
    }

    m_liftParticleCtrl->PlayRefExternal(500);

    m_camera = CreateCameraModeUser(0, 0);
    m_camera->m_updateCallback =
        CameraUpdateCallback(boost::bind(&GunLift::OnCameraUpdate, this, _1));
}

void GunLift::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    SetUpPath(position);
    UpdateMatrices(0.0f);
}

void GunLift::GetSeatTransform(Vector3 *position, Angle3 *rotation) {
    Matrix34 matrix;

    matrix = g_identityMatrix;
    GadgetUtility::GetPartFrameMatrix(&matrix, m_turretModel, 1, 10);

    if (position) {
        GetTranslation(position, &matrix);
    }
    if (rotation) {
        GetRotYXZ(rotation, &matrix);
    }
}

void GunLift::StartDriving(const boost::weak_ptr<CharInfo> &character) {
    TVehicleBase::StartDriving(character);

    m_gunPitch = 0.0f;
    m_speed = 0.0f;

    {
        boost::shared_ptr<CharaColliBase> colli = m_turretModel->GetCollision(1).lock();

        if (colli) {
            boost::shared_ptr<CharaColliAttack> attack =
                CharaColliManagerSingleton::Instance()->GetAttack(colli).lock();

            if (attack) {
                attack->m_damageEnabled = true;
            }
        }
    }

    {
        boost::shared_ptr<CharaColliBase> colli = m_gunModel->GetCollision(2).lock();

        if (colli) {
            boost::shared_ptr<CharaColliAttack> attack =
                CharaColliManagerSingleton::Instance()->GetAttack(colli).lock();

            if (attack) {
                attack->m_damageEnabled = true;
            }
        }
    }

    m_cameraRequest = CreateExternalCameraRequest(
        m_camera, PJSCamera::ExternalCameraRequest::FLAG_DEFAULT_ON_DEATH, PJSCamera::Adjust::None,
        0, PJSCamera::Adjust::None, 0, CameraRequest::FLAG_RESET_START);

    m_gunModel->SetupMotion(2);
    m_gunModel->EnableMotionYMove();
    m_gunModel->RequestMotion(2, 1);
    m_liftFlags.Set(FLAG_GUN_MOTION_ACTIVE);

    m_gunParticleCtrl.reset();
    m_gunParticleCtrl = CreateGadgetParticleCtrl();
    {
        WeakGadgetParticleCtrl weakParticleCtrl;
        weakParticleCtrl.ptr = m_gunParticleCtrl;
        m_gunModel->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
    }
    m_gunParticleCtrl->PlayRefExternal(502);

    m_effect = PlayCommonEffect(&m_position, COMMON_EFFECT_CURSOR_GUN);
    AudioManager::Instance()->Play(SE_Z6055_GUNLIFT3, &m_gunInfo->m_position, 0,
                                   SE_OPTION_POSITION);
}

void GunLift::SendStartJump() {
    boost::shared_ptr<CharInfo> character = GetDriver().lock();

    if (character) {
        character->ReceiveCommand(new Player::StartJumpCommand(4));
    }
}

void GunLift::StopDriving() {
    TVehicleBase::StopDriving();

    {
        boost::shared_ptr<EffectElement> effect = m_effect.lock();

        if (effect) {
            effect->Deactivate();
        }
    }
    m_effect.reset();
    m_gunParticleCtrl.reset();

    m_gunModel->ReleaseMotion(2);
    m_liftFlags.Reset(FLAG_GUN_MOTION_ACTIVE);

    {
        boost::shared_ptr<CharaColliBase> colli = m_turretModel->GetCollision(1).lock();

        if (colli) {
            boost::shared_ptr<CharaColliAttack> attack =
                CharaColliManagerSingleton::Instance()->GetAttack(colli).lock();

            if (attack) {
                attack->m_damageEnabled = false;
            }
        }
    }

    {
        boost::shared_ptr<CharaColliBase> colli = m_gunModel->GetCollision(2).lock();

        if (colli) {
            boost::shared_ptr<CharaColliAttack> attack =
                CharaColliManagerSingleton::Instance()->GetAttack(colli).lock();

            if (attack) {
                attack->m_damageEnabled = false;
            }
        }
    }

    m_gunPitch = 0.0f;
    m_speed = 0.0f;
    ReleaseExternalCameraRequest(m_cameraRequest);

    m_liftFlags.Reset(FLAG_FIRING);
    m_liftFlags.Reset(FLAG_MOVE_SOUND_PLAYING);
    m_moveSound.Stop();
    m_accelerateSound.Stop();
    Vibration::Stop(m_shotVibration);
}

void GunLift::Update(float dt) {
    if (m_vehicleFlags.Test(FLAG_DRIVEN) && m_path.IsValid()) {
        if (m_liftFlags.Test(FLAG_ACCELERATING)) {
            m_speed += *m_speeds->acceleration * dt;
            m_speed = Clamp(m_speed, 0.0f, *m_speeds->maxSpeed);
        } else if (m_speed > *m_speeds->cruiseSpeed) {
            m_speed -= *m_speeds->acceleration * dt;
            m_speed = Max(m_speed, *m_speeds->cruiseSpeed);
        } else {
            m_speed += *m_speeds->cruiseAcceleration * dt;
            m_speed = Clamp(m_speed, 0.0f, *m_speeds->cruiseSpeed);
        }

        if (PathManager::Instance()->AdvanceAlongPath(&m_path, m_speed * dt, PATH_DIRECTION_FORWARD,
                                                      &m_liftInfo->m_position, 0, false)) {
            m_speed = 0.0f;

            if (m_liftFlags.Test(FLAG_MOVE_SOUND_PLAYING)) {
                AudioManager::Instance()->Play(SE_Z6054_GUNLIFT2, &m_turretInfo->m_position, 0,
                                               SE_OPTION_POSITION);
                m_moveSound.Stop();
                m_accelerateSound.Stop();
                m_liftFlags.Reset(FLAG_MOVE_SOUND_PLAYING);
            }
        } else {
            if (!m_liftFlags.Test(FLAG_MOVE_SOUND_PLAYING)) {
                m_moveSound = PlayLoopFollowing(SE_Z6053_GUNLIFT1, &m_liftInfo->m_position, this);
                AudioManager::Instance()->Play(SE_Z6054_GUNLIFT2, &m_turretInfo->m_position, 0,
                                               SE_OPTION_POSITION);
                m_liftFlags.Set(FLAG_MOVE_SOUND_PLAYING);
            }

            if (m_liftFlags.Test(FLAG_ACCELERATING) && !m_accelerateSound.m_owner) {
                m_accelerateSound =
                    PlayLoopFollowing(SE_Z6071_GUNLIFT4, &m_liftInfo->m_position, this);
            }
        }

        if (m_liftFlags.Test(FLAG_GUN_MOTION_ACTIVE)) {
            boost::shared_ptr<_stMtnPlayWork> motion = m_gunModel->GetMotionPlayWork(2).lock();

            if (motion) {
                if (stMtnControlWorkFlag(motion.get(), 0, 3, ST_MTN_FLAG_CTRL_READ)) {
                    m_liftFlags.Reset(FLAG_GUN_MOTION_ACTIVE);
                } else {
                    _stMtnPlayWork *control = motion.get();
                    unsigned short eventId;
                    void *payload;

                    while (stMtnGetEvent(control, 0, &eventId, &payload, 0)) {
                        if (eventId == MOTION_EVENT_SOUND_FRAME) {
                            u32 *sound = static_cast<u32 *>(payload);

                            AudioManager::Instance()->Play(static_cast<u16>(*sound),
                                                           &m_gunInfo->m_position, 0,
                                                           SE_OPTION_POSITION);
                        }
                        control = 0;
                    }
                }
            }
        }
    }

    UpdateMatrices(dt);

    if (m_vehicleFlags.Test(FLAG_DRIVEN)) {
        Vector3 muzzle;
        Vector3 direction(0.0f, 0.0f, -1.0f);

        muzzle = m_gunMatrix * s_muzzleOffset;
        direction = m_gunMatrix.TransformDirection(direction);

        Weapon::Bullet::BulletParam params(GetShotOwner(), Weapon::Bullet::Side::Player, muzzle,
                                           direction, m_liftInfo->m_velocity);
        Weapon::Bullet::BulletHit result =
            Weapon::Bullet::EstimateHit(Weapon::Kind::GunBattery, params, 5.0f);

        if (result.m_isHit) {
            boost::shared_ptr<EffectElement> effect = m_effect.lock();

            if (effect) {
                Matrix34 matrix(m_gunMatrix);

                SetTranslation(&matrix, result.m_position);
                effect->Show();
                effect->SetBaseMatrix(matrix);
            }
        } else {
            boost::shared_ptr<EffectElement> effect = m_effect.lock();

            if (effect) {
                effect->Hide();
            }
        }

        if (m_liftFlags.Test(FLAG_FIRING)) {
            m_shotTimer -= dt;

            if (m_shotTimer < 0.0f) {
                Weapon::Bullet::Create(Weapon::Kind::GunBattery, params);
                m_gunParticleCtrl->Play(503);
                AudioManager::Instance()->Play(SE_WV11_ANTIAIRCRAFT, &muzzle, 0,
                                               SE_OPTION_POSITION);
                m_shotTimer = 0.0625f;
                Vibration::Stop(m_shotVibration);
                m_shotVibration = Vibration::Start(2, Vibration::PAD_ALL);
            }
        }
    }

    m_liftModel->Update(dt);
    m_turretModel->Update(dt);
    m_gunModel->Update(dt);
    m_liftParticleCtrl->Update(dt);
    m_turretParticleCtrl->Update(dt);
    if (m_gunParticleCtrl) {
        m_gunParticleCtrl->Update(dt);
    }
}

/* The path filter of the lift (name inferred). */
static bool IsGunLiftPath(const PathFilterRecord *record) {
    return (record->flags & PATH_FLAG_USER_1) != 0;
}

void GunLift::SetUpPath(const Vector3 *position) {
    PathManager::Instance()->FindNearestPath(&m_path, position, 0.0f, &g_zeroVector, 0,
                                             IsGunLiftPath, 0);

    if (m_path.IsValid()) {
        m_path.MoveToStart();
    }
}

void GunLift::UpdateMatrices(float dt) {
    if (m_path.IsValid()) {
        Vector3 previous(m_liftInfo->m_position);

        m_liftInfo->m_position = m_path.GetPosition();
        m_liftInfo->m_rotation = m_path.GetRotation(true, PATH_DIRECTION_FORWARD);

        if (IsNearZero(dt)) {
            m_liftInfo->m_velocity.Clear();
        } else {
            m_liftInfo->m_velocity = m_liftInfo->m_position - previous;
            m_liftInfo->m_velocity = m_liftInfo->m_velocity / dt;
        }

        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_liftInfo->m_position);
        matrix.RotateY(m_liftInfo->m_rotation.y);
        m_liftModel->SetMatrix(&matrix);
    }

    Matrix34 matrix;

    matrix = g_identityMatrix;
    GadgetUtility::GetPartFrameMatrix(&matrix, m_liftModel, 0, 1);
    GetTranslation(&m_turretInfo->m_position, &matrix);
    GetRotYXZ(&m_turretInfo->m_rotation, &matrix);
    m_turretInfo->m_rotation.y += m_turretYaw;

    matrix = g_identityMatrix;
    matrix.Translate(m_turretInfo->m_position);
    matrix.RotateZ(m_turretInfo->m_rotation.z);
    matrix.RotateX(m_turretInfo->m_rotation.x);
    matrix.RotateY(m_turretInfo->m_rotation.y);
    m_turretModel->SetMatrix(&matrix);

    GadgetUtility::GetPartFrameMatrix(&m_gunMatrix, m_turretModel, 1, 2);
    GetTranslation(&m_gunInfo->m_position, &m_gunMatrix);
    GetRotZXY(&m_gunInfo->m_rotation, &m_gunMatrix);
    m_gunInfo->m_rotation.x += m_gunPitch;

    m_gunMatrix = g_identityMatrix;
    m_gunMatrix.Translate(m_gunInfo->m_position);
    m_gunMatrix.RotateY(m_gunInfo->m_rotation.y);
    m_gunMatrix.RotateX(m_gunInfo->m_rotation.x);
    m_gunMatrix.RotateZ(m_gunInfo->m_rotation.z);
    m_gunModel->SetMatrix(&m_gunMatrix);

    TVehicleBase::SetTransform(&m_turretInfo->m_position, &m_turretInfo->m_rotation);
}

void GunLift::OnCommand(CharCommand *command) {
    switch (command->m_type) {
    case CharCommand::TYPE_ACCELERATE_INPUT: {
        AccelerateInputCommand *input = static_cast<AccelerateInputCommand *>(command);

        m_gunPitch += 1.5f * DegreesToRadians(input->m_input.z);
        m_turretYaw -= 1.5f * DegreesToRadians(input->m_input.x);
        m_gunPitch = Clamp(m_gunPitch, DegreesToRadians(-10.0f), DegreesToRadians(60.0f));
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    case CharCommand::TYPE_CONTROL_VEHICLE:
        switch (static_cast<ControlVehicleCommand *>(command)->m_control) {
        case ControlVehicleCommand::CONTROL_GET_OFF:
            SendStartJump();
            command->m_flags |= CharCommand::FLAG_RECEIVED;
            break;
        case ControlVehicleCommand::CONTROL_ATTACK_PRESSED:
            m_liftFlags.Set(FLAG_FIRING);
            m_shotTimer = 0.0f;
            command->m_flags |= CharCommand::FLAG_RECEIVED;
            break;
        case ControlVehicleCommand::CONTROL_ATTACK_RELEASED:
            m_liftFlags.Reset(FLAG_FIRING);
            Vibration::Stop(m_shotVibration);
            command->m_flags |= CharCommand::FLAG_RECEIVED;
            break;
        case ControlVehicleCommand::CONTROL_ACTION_PRESSED:
            SendStartJump();
            command->m_flags |= CharCommand::FLAG_RECEIVED;
            break;
        case ControlVehicleCommand::CONTROL_JUMP_PRESSED:
            m_liftFlags.Set(FLAG_ACCELERATING);
            break;
        case ControlVehicleCommand::CONTROL_JUMP_RELEASED:
            m_liftFlags.Reset(FLAG_ACCELERATING);
            m_accelerateSound.Stop();
            break;
        }
        break;
    }
}

void GunLift::OnCameraUpdate(CameraUpdateEventArgs &args) {
    if (m_camera) {
        Vector3 eye;

        eye = m_gunMatrix * s_cameraOffset;
        m_camera->SetEye(eye);

        Vector3 target;

        target = m_gunMatrix * s_muzzleOffset;

        Vector3 up(0.0f, 1.0f, 0.0f);

        up = m_gunMatrix.TransformDirection(up);
        target += up;
        m_camera->SetLook(target);
    }
}

void GunLift::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_BLOCKED;

    if (m_vehicleFlags.Test(FLAG_DRIVEN)) {
        param.m_result = ATTACK_RESULT_DAMAGED;

        boost::shared_ptr<CharInfo> character = GetDriver().lock();

        if (character) {
            character->ReceiveCommand(new DamageCommand(1.0f, Vector3(0.0f, 1.0f, 0.0f), 4));
        }
        m_turretParticleCtrl->Play(501);
    }
}

void GunLift::Initialize() {
    SetAvailable(Kind::GunLiftExpress);
    SetAvailable(Kind::GunLiftLocal);
    RequestResource("GUNLIFT.BIN", REQUEST_BIN);
}

void GunLift::Finalize() {}

TVehicleBase *GunLift::CreateExpress(Kind::Id vehicleKind) {
    return new GunLift(TYPE_EXPRESS, vehicleKind);
}

TVehicleBase *GunLift::CreateLocal(Kind::Id vehicleKind) {
    return new GunLift(TYPE_LOCAL, vehicleKind);
}

bool GunLift::UsesInputWithoutCamera() {
    return true;
}

bool GunLift::HasWeapon() {
    return true;
}

} // namespace Vehicle

/* The "GunLift" gadget has no create function. Initialize makes both GunLiftExpress and
 * GunLiftLocal available (Vehicle::SetAvailable) and requests GUNLIFT.BIN. */
GadgetTypeInfo g_gunLiftGadgetTypeInfo = {"GunLift",
                                          Vehicle::GunLift::Initialize,
                                          Vehicle::GunLift::Finalize,
                                          0,
                                          0,
                                          0x80,
                                          0x1518,
                                          4,
                                          0,
                                          0,
                                          0};

/* The static initialiser copies the names into the two gun lift descriptions. */
const Vehicle::Description g_gunLiftExpressDescription = {s_expressName,
                                                          Vehicle::GunLift::CreateExpress};
const Vehicle::Description g_gunLiftLocalDescription = {s_localName, Vehicle::GunLift::CreateLocal};
