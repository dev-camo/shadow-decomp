/* The BatteryBlackKiller vehicle (class described in BatteryBlackKiller.h). File name inferred
 * from the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first).
 *
 * The callbacks it hands to the attack object and to the camera mode are boost::function objects
 * built with boost::bind(&BatteryBlackKiller::method, this, _1); their manager, invoker and copy
 * functions come from the boost headers. */
#include <cstdio>
#include <cstring>
#include "Game/Gadget/Common/BatteryBlackKiller.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Common/CharInfo.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Gadget/Common/CommonGadgetFile.h"
#include "Game/Math/FrameRotationAxes.h"
#include "Game/Gadget/GadgetCommonData.h"
#include "Game/Gadget/GadgetCrash3D.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/GameState/GameState.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Camera/PJSCameraIds.h"
#include "Game/Weapon/Bullet/Bullet.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Weapon/Bullet/BulletHit.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Vehicle/Vehicle.h"
#include "Game/Math/ToRwMatrix.h"
#include "Game/Weapon/Weapon.h"
#include "Game/Gadget/Common/ScatteringWeapon.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Common/ScoreData.h"
#include "Game/Sound/SoundId.h"
#include "Game/Camera/StageCameraSystem.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using Effect::System::EffectElement;
using PJSCamera::CreateExternalCameraRequest;
using PJSCamera::ReleaseExternalCameraRequest;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Camera::CreateCameraModeUser;
using SonicteamUSA::System::Camera::ReleaseCameraModeUser;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;

const char *Vehicle::BatteryBlackKiller::s_name = "BatteryBlackKiller";

/* The ids of the frames that UpdateModel keeps in m_frames (name inferred). */
static const int s_frameIds[4] = {0x7D2, 0x7D1, 0x7D0, 0x7D3};

namespace Vehicle {

BatteryBlackKiller::BatteryBlackKiller(Kind::Id kind)
    : TVehicleBase(kind), m_state(STATE_START), m_shotTimer(0.0f) {
    m_category = CATEGORY_GADGET;
    m_damageTimer = 0.0f;
    m_cameraFrame = 0;
}

BatteryBlackKiller::~BatteryBlackKiller() {
    if (!m_effect.expired()) {
        boost::shared_ptr<EffectElement> effect = m_effect.lock();

        effect->Deactivate();
        m_effect.reset();
    }

    ReleaseExternalCameraRequest(m_cameraRequest);
    ReleaseCameraModeUser(m_camera);
}

void BatteryBlackKiller::OnStart() {
    m_flags.Clear();
    SetMaxHealth(10.0f);
    SetHealth(10.0f);

    memset(m_frames, 0, sizeof(m_frames));
    memset(m_frameMatrices, 0, sizeof(m_frameMatrices));
    m_angles.Clear();

    m_model = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, CommonGadgetFile::BATTERYBK_BIN);
    m_model->CreateModel(0, 0);
    m_model->SetupMotion(0);
    m_model->EnableMotionYMove();
    m_model->EnableMotionLoop(0);
    m_model->RequestMotion(0);
    m_model->SetupMotion(1);
    m_model->EnableMotionLoop(1);
    m_model->RequestMotion(1);
    m_model->EnableMotionYMove();
    UpdateModel();

    ResourceManager *resources = ResourceManager::Instance();
    void *collision =
        resources->GetData(RESOURCE_COMMON_GADGET, CommonGadgetFile::BATTERYBK_COL_RIDE_CCL);

    CreateRideColli(collision);
    CreateHitColli(
        resources->GetData(RESOURCE_COMMON_GADGET, CommonGadgetFile::BATTERYBK_COL_HIT_CCL));
    SetUpAttack();
}

void BatteryBlackKiller::SetUpAttack() {
    boost::shared_ptr<CharaColliBase> colli = GetHitColli();
    boost::weak_ptr<CharaColliAttack> attackRef =
        CharaColliManagerSingleton::Instance()->CreateAttack(colli);

    if (boost::shared_ptr<CharaColliAttack> attack = attackRef.lock()) {
        attack->m_attackEnabled = false;
        attack->m_damageEnabled = true;
        attack->m_damageCallback =
            AttackCallback(boost::bind(&BatteryBlackKiller::OnDamage, this, _1));
    }
}

void BatteryBlackKiller::OnCommand(CharCommand *command) {
    switch (command->m_type) {
    case CharCommand::TYPE_ACCELERATE_INPUT: {
        AccelerateInputCommand *input = static_cast<AccelerateInputCommand *>(command);
        float rate = 20.0f * g_gameState.frameTime.character.time;

        m_angles.x += rate * DegreesToRadians(input->m_input.z);
        m_angles.y -= rate * DegreesToRadians(2.0f * input->m_input.x);

        float minAngle = DegreesToRadians(-20.0f);
        float maxAngle = DegreesToRadians(60.0f);

        if (m_angles.x < minAngle) {
            m_angles.x = minAngle;
        } else if (m_angles.x > maxAngle) {
            m_angles.x = maxAngle;
        }

        AudioManager::Instance()->Play(SE_CN22_BKROTATE, 0, this, SE_OPTION_RENEW, 0, 2);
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
            m_flags.Set(FLAG_SHOOT);
            command->m_flags |= CharCommand::FLAG_RECEIVED;
            break;
        case ControlVehicleCommand::CONTROL_ATTACK_RELEASED:
            command->m_flags |= CharCommand::FLAG_RECEIVED;
            break;
        case ControlVehicleCommand::CONTROL_ACTION_PRESSED:
            SendStartJump();
            command->m_flags |= CharCommand::FLAG_RECEIVED;
            break;
        }
        break;
    }
}

void BatteryBlackKiller::UpdateModel() {
    if (!m_flags.Test(FLAG_FRAMES_FOUND) && m_model) {
        GadgetUtility::FrameSearch search;

        for (int i = 0; i < 4; i++) {
            search.id = s_frameIds[i];
            search.frame = 0;
            m_model->ForAllParts(GadgetUtility::FindFrame, &search);
            m_frames[i] = search.frame;
            m_frameMatrices[i] = search.frame->modelling;
        }

        search.id = 0x7E4;
        search.frame = 0;
        m_model->ForAllParts(GadgetUtility::FindFrame, &search);
        m_cameraFrame = search.frame;

        m_flags.Set(FLAG_FRAMES_FOUND);
    }

    if (m_model) {
        Matrix34 matrix;

        matrix.SetIdentity();
        matrix.Translate(m_position);
        matrix.RotateY(m_rotation.y);
        m_model->SetMatrix(&matrix);
    }

    if (m_frames[0]) {
        RotateY(m_frames[0], rwCOMBINEREPLACE, m_angles.y);
        RwFrameTransform(m_frames[0], &m_frameMatrices[0], rwCOMBINEPOSTCONCAT);
    }

    if (m_frames[1]) {
        RotateX(m_frames[1], rwCOMBINEREPLACE, m_angles.x);
        RwFrameTransform(m_frames[1], &m_frameMatrices[1], rwCOMBINEPOSTCONCAT);
    }
}

void BatteryBlackKiller::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    TVehicleBase::SetTransform(position, rotation);

    if (m_model) {
        Matrix34 matrix;

        matrix.SetIdentity();
        matrix.Translate(*position);
        matrix.RotateY(rotation->y);
        m_model->SetMatrix(&matrix);
    }
}

void BatteryBlackKiller::GetSeatTransform(Vector3 *position, Angle3 *rotation) {
    if (position) {
        RwMatrix *ltm = RwFrameGetLTM(m_frames[3]);

        position->x = ltm->pos.x;
        position->y = ltm->pos.y;
        position->z = ltm->pos.z;
    }

    if (rotation) {
        rotation->y = m_angles.y;
    }
}

void BatteryBlackKiller::OnDamage(AttackCallbackParam &param) {
    if (m_state == STATE_INTACT) {
        if (m_damageTimer > 0.0f) {
            param.m_result = ATTACK_RESULT_BLOCKED;
            return;
        }

        if (boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock()) {
            if (attack->m_kindFlags & (ATTACK_KIND_JUMP | ATTACK_KIND_CHAOS_BLAST)) {
                param.m_result = ATTACK_RESULT_BLOCKED;
                return;
            }

            AddHealth(-param.m_damage);

            if (GetHealth() <= 0.0f) {
                if (boost::shared_ptr<CharInfo> owner = attack->m_owner.lock()) {
                    AddScore(owner, SCORE_BATTERY_BLACK_KILLER);
                }
                param.m_result = ATTACK_RESULT_DESTROYED;
            } else if (param.m_damage > 0.0f) {
                if (m_camera) {
                    CameraManager::Instance()->StartShake(
                        0.5f, SonicteamUSA::System::Camera::CAMERA_SHAKE_MEDIUM, 0);
                }
                if (m_model) {
                    m_model->StartBlink(1.0f);
                }
                param.m_result = ATTACK_RESULT_DAMAGED;
                m_damageTimer = 2.0f;
            } else {
                param.m_result = ATTACK_RESULT_BLOCKED;
            }
            return;
        }
    }

    param.m_result = ATTACK_RESULT_BLOCKED;
}

void BatteryBlackKiller::Update(float dt) {
    if (m_damageTimer > 0.0f) {
        m_damageTimer -= dt;

        if (m_damageTimer <= 0.0f) {
            m_damageTimer = 0.0f;
        }
    }

    if (m_model) {
        m_model->Update(dt);
    }

    switch (m_state) {
    case STATE_START:
        m_state = STATE_INTACT;
        break;
    case STATE_INTACT:
        UpdateShooting(dt);
        break;
    case STATE_EXPLODING:
        Explode(dt);
        break;
    }

    UpdateModel();
}

void BatteryBlackKiller::StartDriving(const boost::weak_ptr<CharInfo> &character) {
    TVehicleBase::StartDriving(character);

    m_camera = CreateCameraModeUser(0, 0);
    m_camera->m_updateCallback =
        CameraUpdateCallback(boost::bind(&BatteryBlackKiller::OnCameraUpdate, this, _1));
    m_cameraRequest = CreateExternalCameraRequest(m_camera, 0, PJSCamera::Adjust::None, 0,
                                                  PJSCamera::Adjust::None, 0, 0);

    m_effect = PlayCommonEffect(&m_position, COMMON_EFFECT_CURSOR_BK);
}

void BatteryBlackKiller::StopDriving() {
    TVehicleBase::StopDriving();

    if (!m_effect.expired()) {
        boost::shared_ptr<EffectElement> effect = m_effect.lock();

        effect->Deactivate();
        m_effect.reset();
    }

    ReleaseExternalCameraRequest(m_cameraRequest);
    ReleaseCameraModeUser(m_camera);
}

float BatteryBlackKiller::Shoot() {
    if (m_frames[2]) {
        RwMatrix *ltm = RwFrameGetLTM(m_frames[2]);
        RwV3d forward = {0.0f, 0.0f, 1.0f};

        RwV3dTransformVector(&forward, &forward, ltm);

        Weapon::Bullet::BulletParam params(GetShotOwner(), Weapon::Bullet::Side::Player,
                                           Vector3(ltm->pos.x, ltm->pos.y, ltm->pos.z),
                                           Vector3(forward.x, forward.y, forward.z),
                                           Vector3(0.0f, 0.0f, 0.0f));

        Weapon::Bullet::Create(Weapon::Kind::BKBattery, params);
        Weapon::PlayShootEffect(Weapon::Kind::BKBattery, ToMatrix34(ltm));
        GadgetUtility::StartVibration(GetShotOwner(), 3);
    }

    return 1.0f;
}

void BatteryBlackKiller::UpdateAimEffect() {
    if (m_frames[2]) {
        RwMatrix *ltm = RwFrameGetLTM(m_frames[2]);
        const RwV3d *position = &ltm->pos;
        RwV3d forward = {0.0f, 0.0f, 1.0f};

        RwV3dTransformVector(&forward, &forward, ltm);

        Weapon::Bullet::BulletParam params(GetShotOwner(), Weapon::Bullet::Side::Player,
                                           Vector3(position->x, position->y, position->z),
                                           Vector3(forward.x, forward.y, forward.z),
                                           Vector3(0.0f, 0.0f, 0.0f));
        Weapon::Bullet::BulletHit result =
            Weapon::Bullet::EstimateHit(Weapon::Kind::BKBattery, params, 5.0f);

        if (result.m_isHit) {
            if (!m_effect.expired()) {
                boost::shared_ptr<EffectElement> effect = m_effect.lock();

                effect->Show();
                effect->SetBasePosition(result.m_position);
            }
        } else if (!m_effect.expired()) {
            boost::shared_ptr<EffectElement> effect = m_effect.lock();

            effect->Hide();
        }
    }
}

void BatteryBlackKiller::SendStartJump() {
    boost::shared_ptr<CharInfo> character = GetDriver().lock();

    if (character) {
        Matrix34 matrix;
        matrix = GetRotatedMatrix(g_identityMatrix, &m_rotation, m_rotateOrder);

        matrix.RotateY(m_angles.y);

        Vector3 direction = matrix.TransformDirection(Vector3(0.0f, 1.0f, 1.0f)).Normalized();

        character->ReceiveCommand(new Player::StartJumpCommand(direction, 4));
    }
}

void BatteryBlackKiller::StartCrashEffect() {
    RpClump *clump = static_cast<RpClump *>(ResourceManager::Instance()->GetData(
        RESOURCE_COMMON_GADGET, CommonGadgetFile::BATTERYBK_CRSH_DFF));

    if (clump) {
        boost::shared_ptr<TVehicleBase> self = GetSelf().lock();
        EffectCrash3DRParams effect(self);

        effect.position.y += 10.0f;
        effect.speed = 1.3f;
        effect.clump = clump;
        effect.playsEffects = 1;
        effect.time = 150;
        SetEffectCrash3D_R(&effect);
        PlayCommonEffect(&effect.position, COMMON_EFFECT_BKBROBJ);
    }
}

void BatteryBlackKiller::UpdateShooting(float dt) {
    if (m_shotTimer > 0.0f) {
        m_shotTimer -= dt;
        m_flags.Reset(FLAG_SHOOT);
    } else if (m_flags.Test(FLAG_SHOOT)) {
        m_shotTimer = Shoot();
    }

    if (GetHealth() <= 0.0f) {
        SendStartJump();
        m_state = STATE_EXPLODING;
    }
}

void BatteryBlackKiller::Explode(float dt) {
    StartCrashEffect();

    Vector3 position(m_position);

    position.y += 20.0f;
    SpawnScatteringWeapon(position, m_rotation, Vector3(0.0f, 10.0f, 0.0f),
                          Weapon::Kind::BlackBarrel, -1);
    Finish();
}

void BatteryBlackKiller::OnCameraUpdate(CameraUpdateEventArgs &args) {
    if (m_camera) {
        RwMatrix *ltm = RwFrameGetLTM(m_cameraFrame);
        Vector3 eye(ltm->pos.x, ltm->pos.y, ltm->pos.z);

        m_camera->SetEye(eye);

        RwMatrix *aim = RwFrameGetLTM(m_frames[2]);
        RwV3d forward = {0.0f, 0.0f, 1.0f};

        RwV3dTransformVector(&forward, &forward, aim);
        forward.x = 55.0f * forward.x;
        forward.y = 55.0f * forward.y;
        forward.z = 55.0f * forward.z;
        forward.x += aim->pos.x;
        forward.y += aim->pos.y;
        forward.z += aim->pos.z;

        Vector3 target(forward.x, forward.y, forward.z);

        m_camera->SetLook(target);
        UpdateAimEffect();
    }
}

void BatteryBlackKiller::Initialize() {
    printf("%s::Initialize\n", s_name);
    SetAvailable(Kind::BatteryBlackKiller);
    RequestResourceByIndex(CommonGadgetFile::BATTERYBK_BIN, REQUEST_BIN);
    RequestResourceByIndex(CommonGadgetFile::BATTERYBK_CRSH_DFF, REQUEST_FILE);
}

void BatteryBlackKiller::Finalize() {
    printf("%s::Finalize\n", s_name);
}

TVehicleBase *BatteryBlackKiller::Create(Kind::Id kind) {
    return new BatteryBlackKiller(kind);
}

bool BatteryBlackKiller::IsMobile() {
    return false;
}

bool BatteryBlackKiller::UsesInputWithoutCamera() {
    return true;
}

bool BatteryBlackKiller::HasWeapon() {
    return true;
}

} // namespace Vehicle

/* The descriptor of the gadget type "BatteryBlackKiller" (layout in GadgetTypeInfo.h). Its name,
 * like the name of the vehicle kind record below, is copied in by the static initialiser. */
GadgetTypeInfo g_batteryBlackKillerGadgetTypeInfo = {
    Vehicle::BatteryBlackKiller::s_name,
    Vehicle::BatteryBlackKiller::Initialize,
    Vehicle::BatteryBlackKiller::Finalize,
    0,
    0,
    0x80,
    0x39,
    4,
    0,
    0,
    0,
};

/* The description of Vehicle::Kind::BatteryBlackKiller. */
const Vehicle::Description g_batteryBlackKillerDescription = {Vehicle::BatteryBlackKiller::s_name,
                                                              Vehicle::BatteryBlackKiller::Create};
