/* FleetHolder (class name from RTTI); original filename unknown. The definitions are in the
 * original's order: this compiler writes a file's functions last to first, and the strings at USA
 * (GUPE8P) 0x804B684C-0x804B6BC4 follow the source. */
/* Matching workaround: <vector> is included first. Behind the Boost headers it would make the
 * compiler write at() of the vector of cannons (USA (GUPE8P) 0x800D11C4) and its text (0x804B6EE8)
 * in front of the dispose and get_deleter functions of the shared pointers' counters
 * (0x800D1068-0x800D11C4) and the type names of their deleters (0x804B6E50-0x804B6EE8), not behind
 * them. Revisit when the original's include order is known. */
#include <vector>
/* Matching workaround: CharaColliBaseCharInfo.h and TNumEdit.h are included for the RTTI data that
 * their never-called stand-in functions emit (see TNumEdit.h). CharaColliBaseCharInfo.h comes
 * before TNumEdit.h, as the names do at the start of the unit's .rodata (USA (GUPE8P) 0x804B6744
 * SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo, then CharaColliBase, then the TNumEdit
 * names at 0x804B67B4). The zero bytes in front of the names and behind them (0x804B6728 and
 * 0x804B67E8) are the templates of ToRwV3d.h, which CharaColliBaseCharInfo.h includes through
 * RangeBase.h, and of EffectLauncher.h, which GadgetCrash3D.h includes. Revisit when the original
 * inline functions behind that data are found. */
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/GadgetCollision.h"
#include "Game/GadgetParamCursor.h"
#include "Game/TNumEdit.h"
#include "Game/FleetHolder.h"
#include "Game/EggFleet.h"
#include "Game/GadgetCrash3D.h"
#include "Game/GadgetModelInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/MinMax.h"
#include "Game/Target.h"
#include "Game/RangeBase.h"
#include "Game/CommonBomb.h"
#include "Game/Geometry.h"
#include "Game/CollisionManager.h"
#include "Game/AttackCallback.h"
#include "boost/weak_ptr.hpp"
#include "boost/function.hpp"
#include "boost/bind.hpp"
#include "Game/AudioManager.h"
#include "Game/MissionManager.h"
#include "Game/CameraManager.h"
#include "Game/Mission.h"
#include "Game/MotionControl.h"
#include "Game/GameState.h"
#include "Game/SetAdapter.h"
#include "Game/CharaColliAttack.h"
#include "Game/GiMissionTarget.h"
#include "Game/VibrationRequest.h"
#include "Game/GadgetParticleCtrl.h"
#include "Game/ResourceManager.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/GadgetUtility.h"
#include "Game/ResourceRequest.h"
#include "Game/AngleConversion.h"
#include "Game/DebugDisp.h"
#include "Game/Geometry.h"
#include "Game/PlayerManager.h"
#include "Game/Random.h"
#include "Game/TaskManager.h"
#include "Game/ScoreData.h"
#include "Game/SoundId.h"
#include <cmath>

using Sonicteam::System::Geometry::Line;
using Sonicteam::System::Geometry::Sphere;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Collision::CollisionResultIterator;

/* The fleet configurations, one per kind, and the tuning values they and the cannons use (names
 * inferred from their use). */
static const float s_battleFleetHealth = 80.0f;
static const float s_motherShipHealth = 120.0f;
static const float s_battleFleetTargetOffsetZ = MetersToUnits(50.0f);
static const float s_motherShipTargetOffsetZ = MetersToUnits(125.0f);
static Vector3 s_battleFleetMissionTargetOffset(0.0f, 200.0f, -600.0f);
static Vector3 s_motherShipMissionTargetOffset(0.0f, -200.0f, -1400.0f);
static const float s_battleFleetMissionTargetFarDistance =
    MetersToUnits(100.0f) + std::fabs(s_battleFleetMissionTargetOffset.z);
static const float s_motherShipMissionTargetFarDistance =
    MetersToUnits(100.0f) + std::fabs(s_motherShipMissionTargetOffset.z);
static const float s_muzzleDistance = MetersToUnits(10.0f);
static const float s_bulletRadius = MetersToUnits(1.5f);
static const float s_bulletSpeed = MetersToUnits(25.0f);
static const float s_bulletHomingRange = MetersToUnits(1.0f);
static const float s_bulletMaxDistance = MetersToUnits(1000.0f);

static const int s_battleFleetBaseFrames[] = {0xFDF5C, 0xFDF5D, 0xFDF5E};
static const int s_battleFleetCannonEmitters[] = {1, 2, 3};
static const int s_motherShipBaseFrames[] = {0xFDF62, 0xFDF63, 0xFDF64, 0xFDF65,
                                             0xFDF66, 0xFDF67, 0xFDF68, 0xFDF69};
static const int s_motherShipCannonEmitters[] = {1, 2, 3, 4, 5, 6, 7, 8};

static EggFleetConfig s_battleFleetConfig = {
    &s_battleFleetHealth,
    s_battleFleetTargetOffsetZ,
    3,
    s_battleFleetBaseFrames,
    s_battleFleetCannonEmitters,
    true,
    5,
    SCORE_CANYON_EGG_BATTLE_FLEET,
    SE_Z3070_EGSHIPCRUISE,
    SE_Z3071_EGSHIPFIRE,
    SE_Z3072_EGSHIPEXPLOSION,
    &s_battleFleetMissionTargetOffset,
    s_battleFleetMissionTargetFarDistance,
    0,
};
static EggFleetConfig s_motherShipConfig = {
    &s_motherShipHealth,
    s_motherShipTargetOffsetZ,
    8,
    s_motherShipBaseFrames,
    s_motherShipCannonEmitters,
    false,
    -2,
    SCORE_CANYON_EGG_MOTHER_FLEET,
    SE_Z3070_EGSHIPCRUISE,
    SE_Z3071_EGSHIPFIRE,
    SE_Z3072_EGSHIPEXPLOSION,
    &s_motherShipMissionTargetOffset,
    s_motherShipMissionTargetFarDistance,
    1,
};
EggFleetConfig g_eggFleetConfigs[] = {s_battleFleetConfig, s_motherShipConfig};

const char *EggCannonBullet::s_name = "EggCannonBullet";

EggCannonBullet::EggCannonBullet(Task *parent, const Vector3 &start, const Vector3 &direction,
                                 const Vector3 &target)
    : Task(parent), m_state(STATE_HOMING), m_targetPosition(target), m_direction(direction),
      m_distance(0.0f), m_spin(0.0f) {
    m_name = s_name;
    m_direction.Normalize();
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_EGG_CANNON, CharInfo::CATEGORY_GADGET);
    m_charInfo->m_position = start;
    m_charInfo->m_rotation = AnglesToRotation(ForwardToAngles(m_direction));

    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "EGGFLEET.BIN");
    m_model->CreateModel("CannonBullet", 0);
    m_model->EnableCollisionSetting("CannonBulletColli", boost::weak_ptr<CharInfo>(m_charInfo));
    m_model->m_collisionCallback =
        ColliDetectCallback(boost::bind(&EggCannonBullet::OnCollision, this, _1));
    {
        boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> probe =
            m_model->GetCollision("CannonBulletColli").lock();
        if (probe) {
            probe->SetRangeFlags(0x100100, -1);
        }
        boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack =
            m_model->CreateAttack("CannonBulletColli").lock();
        if (attack) {
            attack->SetDamageCallback(
                ATTACK_LEVEL_1, AttackCallback(boost::bind(&EggCannonBullet::OnDamage, this, _1)));
        }
    }

    m_target = Target::Create(boost::weak_ptr<CharInfo>(m_charInfo),
                              Target::Status::Weapon | Target::Status::LookAt);
    m_target->SetFlags(Target::Status::Enabled);
    UpdateModelMatrix();

    m_particleCtrl = CreateGadgetParticleCtrl();
    {
        WeakGadgetParticleCtrl weakParticleCtrl;
        weakParticleCtrl.ptr = m_particleCtrl;
        m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
        m_particleCtrl->Play(-1);
        m_particleCtrl->PlayRefExternal(-1);
    }
}

EggCannonBullet::~EggCannonBullet() {}

void EggCannonBullet::Update(float dt) {
    switch (m_state) {
    case STATE_HOMING: {
        Vector3 direction(m_direction);
        Vector3 toTarget(m_targetPosition - m_charInfo->m_position);
        toTarget.Normalize();
        direction.Normalize();
        float angle = AngleBetween(&direction, &toTarget);
        Vector3 axis(Cross(direction, toTarget));
        float turn = dt * DegreesToRadians(150.0f);
        Matrix34 rotation(GetAxisAngleMatrix(axis, angle < turn ? angle : turn));
        m_direction = rotation * m_direction;
        m_charInfo->m_velocity = m_direction * (s_bulletSpeed * dt);

        Vector3 distance(m_targetPosition - m_charInfo->m_position);
        distance.y = 0.0f;
        if (distance.Length() < s_bulletHomingRange) {
            m_state = STATE_STRAIGHT;
        }
        m_spin += dt * DegreesToRadians(720.0f);
        break;
    }
    case STATE_STRAIGHT:
        m_charInfo->m_velocity = m_direction * (s_bulletSpeed * dt);
        m_spin += dt * DegreesToRadians(720.0f);
        break;
    case STATE_HIT:
        m_model->DisableCollisionSetting("CannonBulletColli");
        CreateCommonBomb(&m_charInfo->m_position, 1, 7, 3.0f);
        m_particleCtrl->Stop();
        Finish();
        return;
    }

    m_charInfo->m_position += m_charInfo->m_velocity;
    m_charInfo->m_rotation = AnglesToRotation(ForwardToAngles(m_direction));
    m_charInfo->m_rotation.z = m_spin;
    m_distance += m_charInfo->m_velocity.Length();
    UpdateModelMatrix();
    m_model->Update(dt);
    if (m_particleCtrl) {
        m_particleCtrl->Update(dt);
    }
    if (m_distance > s_bulletMaxDistance) {
        m_state = STATE_HIT;
        return;
    }

    boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> probe =
        m_model->GetCollision("CannonBulletColli").lock();
    if (probe) {
        Sphere sphere(&m_charInfo->m_position, s_bulletRadius);
        Vector3 motion(m_charInfo->m_velocity);
        boost::shared_ptr<SonicteamUSA::System::Collision::CollisionResultList> hits(
            CollisionManagerSingleton::Instance()->FindHitsAlongMotion(
                &sphere, &motion, COLLISION_QUERY_ALL, probe->GetGroup(), 0, 0, 0, false));
        if (hits) {
            for (CollisionResultIterator iterator = hits->Begin(); iterator != hits->End();
                 iterator++) {
                if ((*iterator)->m_range->m_flags & 0x40018) {
                    continue;
                }
                boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> target =
                    (*iterator)->GetTarget().lock();
                if (target && target == probe) {
                    continue;
                }
                m_state = STATE_HIT;
                return;
            }
        }
    }
}

void EggCannonBullet::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix(g_identityMatrix);
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateZ(m_charInfo->m_rotation.z);
        m_model->SetMatrix(&matrix);
    }
    if (m_target) {
        m_target->SetPosition(m_charInfo->m_position);
    }
}

void EggCannonBullet::OnCollision(ColliDetectArgs &args) {
    if (m_state != STATE_HIT) {
        m_state = STATE_HIT;
    }
}

void EggCannonBullet::OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_DESTROYED;
    if (m_state != STATE_HIT) {
        m_state = STATE_HIT;
    }
}

/* Matching workaround: stands in for a function that the linker removed. The compiler creates a
 * function's constants when it generates the function, and it generates a file's last function
 * first. 100.0f (USA (GUPE8P) 0x805F3140) stands between the 180.0f of EggCannon::AimBarrel and the
 * 150.0f of EggCannonBullet::Update, but the only code left that reads it is the static initialiser
 * (s_muzzleDistance), which is generated last. So a function between those two used it. The E3 2005
 * prototype (G9SJ8P) has the constant at the same place (0x805BD490) and lacks the function as
 * well. Whose function it was and what it did is not known. Revisit if a build that keeps it turns
 * up. */
float UnkDeadStripped_800CF83C() {
    return 100.0f;
}

EggCannon::EggCannon(u32 index, EggFleet *fleet)
    : m_index(index), m_fleet(fleet), m_yaw(0.0f), m_pitch(0.0f) {
    m_baseInfo = CreateGadgetCharInfo(CharInfo::ID_EGG_CANNON, CharInfo::CATEGORY_GADGET);
    m_baseInfo->m_rotateOrder = ROTATE_ORDER_YXZ;
    m_barrelInfo = CreateGadgetCharInfo(CharInfo::ID_EGG_CANNON, CharInfo::CATEGORY_GADGET);
    m_barrelInfo->m_rotateOrder = ROTATE_ORDER_YXZ;

    m_baseModel = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "EGGFLEET.BIN");
    m_baseModel->CreateModel("CannonBase", 0);
    m_barrelModel = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "EGGFLEET.BIN");
    m_barrelModel->CreateModel("CannonBarrel", 0);

    m_baseModel->EnableCollisionSetting("CannonBaseColli", boost::weak_ptr<CharInfo>(m_baseInfo));
    m_barrelModel->EnableCollisionSetting("CannonBarrelColli",
                                          boost::weak_ptr<CharInfo>(m_barrelInfo));

    {
        boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> baseAttack =
            m_baseModel->CreateAttack("CannonBaseColli").lock();
        boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> barrelAttack =
            m_barrelModel->CreateAttack("CannonBarrelColli").lock();
        if (baseAttack) {
            baseAttack->m_attackEnabled = false;
            baseAttack->m_damageEnabled = true;
            baseAttack->m_damageCallback =
                AttackCallback(boost::bind(&EggCannon::DamageCallback, this, _1));
        }
        if (barrelAttack) {
            barrelAttack->m_attackEnabled = false;
            barrelAttack->m_damageEnabled = true;
            barrelAttack->m_damageCallback =
                AttackCallback(boost::bind(&EggCannon::DamageCallback, this, _1));
        }
    }

    m_target = Target::Create(boost::weak_ptr<CharInfo>(m_baseInfo),
                              Target::Status::Weapon | Target::Status::LookAt);
    m_target->SetFlags(Target::Status::Enabled);

    AttachBase();
    UpdateBaseModelMatrix();
    AttachBarrel();
    UpdateBarrelModelMatrix();
}

EggCannon::~EggCannon() {}

void EggCannon::Update(float dt) {
    boost::shared_ptr<CharInfo> player =
        PlayerManager::Instance()->GetNearestPlayer(&m_baseInfo->m_position).lock();

    AttachBase();
    if (player) {
        AimBase(dt, player);
    }
    UpdateBaseModelMatrix();
    AttachBarrel();
    if (player) {
        AimBarrel(dt, player);
    }
    UpdateBarrelModelMatrix();
    m_baseModel->Update(dt);
    m_barrelModel->Update(dt);

    if (m_fleet->m_flags.Test(EggFleet::FLAG_BLINK)) {
        if (g_gameState.clock.stageFrameCount & 2) {
            m_baseModel->Hide();
            m_barrelModel->Hide();
        } else {
            m_baseModel->Show();
            m_barrelModel->Show();
        }
    } else if (m_fleet->m_flags.Test(EggFleet::FLAG_BLINK_END)) {
        m_baseModel->Show();
        m_barrelModel->Show();
    }

    if (m_flags.Test(FLAG_FIRE)) {
        Vector3 direction(0.0f, 1.0f, 0.0f);
        direction = m_barrelMatrix * direction;
        direction = direction - m_barrelInfo->m_position;
        direction.Normalize();
        Vector3 start(m_barrelInfo->m_position + direction * s_muzzleDistance);
        new EggCannonBullet(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), start,
                            direction, player->m_position);
        AudioManager::Instance()->Play(m_fleet->m_config->m_fireSoundId, &m_barrelInfo->m_position,
                                       0, SE_OPTION_POSITION);
        m_flags.Reset(FLAG_FIRE);
    }
}

void EggCannon::UpdateModels() {
    AttachBase();
    UpdateBaseModelMatrix();
    AttachBarrel();
    UpdateBarrelModelMatrix();
    m_baseModel->UpdateMotion();
    m_baseModel->DrawDebug();
    m_barrelModel->UpdateMotion();
    m_barrelModel->DrawDebug();
}

void EggCannon::AttachBase() {
    if (m_baseModel) {
        int frame = m_fleet->m_config->m_baseFrames[m_index];
        GadgetUtility::GetPartFrameMatrix(&m_baseMatrix, m_fleet->m_model,
                                          m_fleet->m_holder->m_params.kind, frame);
    }
}

void EggCannon::AimBase(float dt, boost::shared_ptr<CharInfo> player) {
    Matrix34 inverse(m_baseMatrix.Inverse());
    Vector3 direction(inverse * player->m_position);
    Vector3 forward(0.0f, 0.0f, 1.0f);
    direction.y = 0.0f;
    direction.Normalize();
    Vector3 side(Cross(forward, direction));
    m_yaw = AngleBetween(&forward, &direction);
    if (side.y < 0.0f) {
        m_yaw = -m_yaw;
    }
}

void EggCannon::UpdateBaseModelMatrix() {
    if (m_baseModel) {
        Matrix34 yaw(g_identityMatrix);
        yaw.RotateY(m_yaw);
        m_baseMatrix = m_baseMatrix * yaw;
        GetMatrixTranslation(&m_baseInfo->m_position, &m_baseMatrix);
        GetRotYXZ(&m_baseInfo->m_rotation, &m_baseMatrix);
        m_baseModel->SetMatrix(&m_baseMatrix);
    }
}

void EggCannon::AttachBarrel() {
    if (m_barrelModel) {
        GadgetUtility::GetPartFrameMatrix(&m_barrelMatrix, m_baseModel, 2, 0xFDF60);
    }
}

void EggCannon::AimBarrel(float dt, boost::shared_ptr<CharInfo> player) {
    Matrix34 inverse(m_barrelMatrix.Inverse());
    Vector3 direction(inverse * player->m_position);
    Vector3 up(0.0f, 1.0f, 0.0f);
    direction.x = 0.0f;
    direction.Normalize();
    /* Unused: the original computes this cross product too (USA (GUPE8P) 0x800CE978) but the pitch
     * is not signed, unlike the yaw in AimBase. */
    Vector3 side(Cross(up, direction));
    m_pitch = AngleBetween(&up, &direction);
    m_pitch = Clamp(m_pitch, DegreesToRadians(0.0f), DegreesToRadians(60.0f));
}

void EggCannon::UpdateBarrelModelMatrix() {
    if (m_barrelModel) {
        Matrix34 pitch(g_identityMatrix);
        pitch.RotateX(m_pitch);
        m_barrelMatrix = m_barrelMatrix * pitch;
        GetMatrixTranslation(&m_barrelInfo->m_position, &m_barrelMatrix);
        GetRotYXZ(&m_barrelInfo->m_rotation, &m_barrelMatrix);
        m_barrelModel->SetMatrix(&m_barrelMatrix);
    }
    if (m_target) {
        m_target->SetPosition(m_barrelInfo->m_position);
    }
}

void EggCannon::Destroy() {
    if (!m_fleet->m_flags.Test(EggFleet::FLAG_DESTROYED)) {
        if (m_fleet->m_particleCtrl) {
            m_fleet->m_particleCtrl->PlayRefExternal(m_fleet->m_config->m_cannonEmitters[m_index]);
        }
        Vibration::Start(8, Vibration::PAD_ALL);
    }

    EffectCrash3DRParams baseEffect(m_baseInfo, 0);
    baseEffect.clump = static_cast<RpClump *>(
        ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, "CN0402EGGCANONBASEBRK.DFF"));
    baseEffect.groundY = m_baseInfo->m_position.y;
    baseEffect.speed = 1.0f;
    baseEffect.bounce = 0;
    baseEffect.playsEffects = 1;
    SetEffectCrash3D_R(&baseEffect);

    EffectCrash3DRParams barrelEffect(m_barrelInfo, 0);
    barrelEffect.clump = static_cast<RpClump *>(
        ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, "CN0402EGGCANONBRLBRK.DFF"));
    /* The barrel's effect also starts at the base's height. */
    barrelEffect.groundY = m_baseInfo->m_position.y;
    barrelEffect.speed = 1.0f;
    barrelEffect.bounce = 0;
    barrelEffect.playsEffects = 1;
    SetEffectCrash3D_R(&barrelEffect);
}

void EggCannon::DamageCallback(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
    EggFleetData *data = dynamic_cast<EggFleetData *>(m_fleet->m_owner->m_adapterState);
    data->m_cannonHealth[m_index] -= param.m_damage;
    param.m_result = ATTACK_RESULT_DAMAGED;
    if (data->m_cannonHealth[m_index] < 0.0001f) {
        if (!m_fleet->IsCannonDestroyed(m_index)) {
            m_fleet->DamageCallback(12.0f, GetAttacker(param));
            m_fleet->AddDestroyedCannon(m_index);
        }
        param.m_result = ATTACK_RESULT_DESTROYED;
    }
}

EggFleet::EggFleet(FleetHolder *holder, SetAdapter *owner)
    : m_holder(holder), m_owner(owner), m_state(STATE_WAIT), m_movedDistance(0.0f),
      m_blinkTime(0.0f) {
    m_config = &g_eggFleetConfigs[m_holder->m_params.kind];
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_EGG_FLEET, CharInfo::CATEGORY_GADGET);
    m_charInfo->m_rotateOrder = ROTATE_ORDER_YXZ;
    ReadOwner(owner);
    if (owner->m_adapterState == 0) {
        EggFleetData *data = new EggFleetData;
        owner->SetState(data);
        data->m_health = *m_config->m_health;
        for (u32 i = 0; i < m_config->m_cannonCount; i++) {
            data->m_cannonHealth[i] = 4.0f;
        }
    }

    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "EGGFLEET.BIN");
    m_model->CreateModel(m_holder->m_params.kind, 0);
    m_model->EnableCollisionSetting(m_holder->m_params.kind, boost::weak_ptr<CharInfo>(m_charInfo));
    {
        boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack =
            m_model->CreateAttack(m_holder->m_params.kind).lock();
        if (attack) {
            attack->m_attackEnabled = false;
            attack->m_damageEnabled = true;
            attack->m_damageCallback = AttackCallback(boost::bind(&EggFleet::OnDamage, this, _1));
        }
    }

    m_target = Target::Create(Target::Status::Weapon);
    m_target->SetFlags(Target::Status::Enabled);
    m_missionTarget =
        GiMissionTarget::Create(Mission::Type::Dark, m_config->m_missionTargetUpsideDown);
    m_missionTarget->SetFarDistance(m_config->m_missionTargetFarDistance);
    m_missionTarget->SetVisible(true);
    UpdateModelMatrix();

    m_particleCtrl = CreateGadgetParticleCtrl();
    {
        WeakGadgetParticleCtrl weakParticleCtrl;
        weakParticleCtrl.ptr = m_particleCtrl;
        m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
        if (m_config->m_playsEmitter) {
            m_particleCtrl->PlayRefExternal(m_config->m_emitter);
        }
    }

    m_cannons.clear();
    m_destroyedCannons.clear();
    m_cannons.reserve(m_config->m_cannonCount);
    m_destroyedCannons.reserve(m_config->m_cannonCount);
    for (u32 i = 0; i < m_config->m_cannonCount; i++) {
        m_cannons.push_back(boost::shared_ptr<EggCannon>(new EggCannon(i, this)));
    }
}

EggFleet::~EggFleet() {
    m_sound.Stop();
}

void EggFleet::Update(float dt) {
    if (!m_destroyedCannons.empty()) {
        for (std::vector<u32>::iterator it = m_destroyedCannons.begin();
             it != m_destroyedCannons.end(); ++it) {
            RemoveCannon(*it);
        }
        m_destroyedCannons.clear();
    }

    switch (m_state) {
    case STATE_WAIT:
        if (m_flags.Test(FLAG_ACTIVATE)) {
            m_sound = PlayLoop(m_config->m_soundId, this);
            m_fireTimer = m_holder->m_params.fireTiming;
            m_state = STATE_ACTIVE;
            m_flags.Reset(FLAG_ACTIVATE);
        }
        break;
    case STATE_ACTIVE:
        if (m_flags.Test(FLAG_DESTROYED)) {
            Destroy();
            ShowDestruction();
            m_flags.Reset(FLAG_DESTROYED);
        }
        break;
    case STATE_DESTROYED:
        if (m_flags.Test(FLAG_RESTART_PARTICLES)) {
            m_particleCtrl = CreateGadgetParticleCtrl();

            WeakGadgetParticleCtrl weakParticleCtrl;
            weakParticleCtrl.ptr = m_particleCtrl;
            m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
            m_particleCtrl->Play(-1);
            m_particleCtrl->PlayRefExternal(-1);
            m_flags.Reset(FLAG_RESTART_PARTICLES);
        }
        break;
    }

    switch (m_state) {
    case STATE_WAIT:
        if (IsPlayerInRange()) {
            m_flags.Set(FLAG_ACTIVATE);
        }
        break;
    case STATE_ACTIVE:
        if (m_movedDistance < m_holder->m_params.moveLength) {
            Vector3 direction(0.0f, 0.0f, 1.0f);
            float step = dt * m_holder->m_params.moveSpeed;
            m_movedDistance += step;
            float excess = m_movedDistance;
            if (excess > m_holder->m_params.moveLength) {
                excess -= m_holder->m_params.moveLength;
                step -= excess;
                m_movedDistance = m_holder->m_params.moveLength;
            }
            direction = RotateZ(direction, m_charInfo->m_rotation.z);
            direction = RotateX(direction, m_charInfo->m_rotation.x);
            direction = RotateY(direction, m_charInfo->m_rotation.y);
            direction *= step;
            m_charInfo->m_position += direction;
        }
        if (!m_cannons.empty()) {
            m_fireTimer -= dt;
            if (m_fireTimer < 0.0f) {
                u32 index = RandomInt(m_cannons.size());
                m_cannons.at(index)->Fire();
                m_fireTimer = m_holder->m_params.fireTiming;
            }
        }
        break;
    case STATE_DESTROYED:
        if (m_holder->m_params.kind == FleetHolderParams::KIND_BATTLE) {
            boost::shared_ptr<_stMtnPlayWork> work = m_model->GetMotionPlayWork(0).lock();
            if (work && stMtnControlWorkFlag(work.get(), 0, 3, ST_MTN_FLAG_CTRL_READ)) {
                m_holder->Finish();
            }
        }
        break;
    }

    UpdateModelMatrix();
    m_model->Update(dt);
    if (m_particleCtrl) {
        m_particleCtrl->Update(dt);
    }
    if (m_flags.Test(FLAG_BLINK)) {
        m_blinkTime -= dt;
        if (m_blinkTime < 0.0f) {
            m_model->Show();
            m_flags.Set(FLAG_BLINK_END);
            m_flags.Reset(FLAG_BLINK);
        } else if (g_gameState.clock.stageFrameCount & 2) {
            m_model->Hide();
        } else {
            m_model->Show();
        }
    } else {
        m_flags.Reset(FLAG_BLINK_END);
    }
    for (std::vector<boost::shared_ptr<EggCannon> >::iterator it = m_cannons.begin();
         it != m_cannons.end(); ++it) {
        (*it)->Update(dt);
    }
}

void EggFleet::ResetFromOwner() {
    ReadOwner(m_owner);
    UpdateModelMatrix();
    m_model->UpdateMotion();
    m_model->DrawDebug();
    DrawDebug();
    for (std::vector<boost::shared_ptr<EggCannon> >::iterator it = m_cannons.begin();
         it != m_cannons.end(); ++it) {
        (*it)->UpdateModels();
    }
}

void EggFleet::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    m_state = STATE_WAIT;
    m_movedDistance = 0.0f;
}

void EggFleet::UpdateModelMatrix() {
    Vector3 position = m_charInfo->m_position;
    position.z -= m_config->m_targetOffsetZ;

    Matrix34 matrix(g_identityMatrix);
    matrix.Translate(m_charInfo->m_position);
    matrix.RotateZ(m_charInfo->m_rotation.z);
    matrix.RotateX(m_charInfo->m_rotation.x);
    matrix.RotateY(m_charInfo->m_rotation.y);
    if (m_model) {
        m_model->SetMatrix(&matrix);
    }
    if (m_target) {
        m_target->SetPosition(position);
    }
    if (m_missionTarget) {
        Vector3 offset = matrix.TransformDirection(*m_config->m_missionTargetOffset);
        const Vector3 &targetPosition = offset + m_charInfo->m_position;
        m_missionTarget->SetPosition(targetPosition);
    }
    if (m_sound.m_owner) {
        m_sound.SetPosition(&position);
    }
}

bool EggFleet::IsPlayerInRange() {
    boost::shared_ptr<CharInfo> player =
        PlayerManager::Instance()->GetNearestPlayer(&m_charInfo->m_position).lock();
    if (!player) {
        return false;
    }

    Vector3 center = m_charInfo->m_position;
    Vector3 playerPosition = player->m_position;
    center.y = 0.0f;
    playerPosition.y = 0.0f;
    Vector3 distance = playerPosition - center;
    if (distance.Length() > m_holder->m_params.rangeR) {
        return false;
    }
    if (player->m_position.y - m_charInfo->m_position.y > m_holder->m_params.rangeHeight) {
        return false;
    }
    return true;
}

void EggFleet::OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_DAMAGED;
    DamageCallback(param.m_damage, GetAttacker(param));
    if (m_flags.Test(FLAG_DESTROYED)) {
        param.m_result = ATTACK_RESULT_DESTROYED;
    }
}

void EggFleet::DamageCallback(float damage, boost::shared_ptr<CharInfo> attacker) {
    if (!m_flags.Test(FLAG_DESTROYED) && m_state != STATE_DESTROYED) {
        EggFleetData *data = dynamic_cast<EggFleetData *>(m_owner->m_adapterState);
        data->m_health -= damage;
        if (data->m_health < 0.0001f) {
            m_flags.Set(FLAG_DESTROYED);
            m_flags.Reset(FLAG_BLINK);
            if (attacker) {
                AddScore(attacker, m_config->m_scoreId);
            }
        } else {
            m_flags.Set(FLAG_BLINK);
            m_blinkTime = 0.5f;
        }
    }
}

void EggFleet::Destroy() {
    m_sound.Stop();

    Vector3 position = m_charInfo->m_position;
    position.z -= m_config->m_targetOffsetZ;
    AudioManager::Instance()->Play(m_config->m_destroySoundId, &position, 0, SE_OPTION_POSITION);

    for (std::vector<boost::shared_ptr<EggCannon> >::iterator it = m_cannons.begin();
         it != m_cannons.end(); ++it) {
        (*it)->Destroy();
    }
    m_cannons.clear();

    CameraManager::Instance()->StartShake(2.0f, 1.0f, 20.0f, 0);
    Vibration::StartTimed(7, 2.0f, Vibration::PAD_ALL);
    m_owner->DeactivateAndKeepState();

    {
        boost::shared_ptr<Mission::Mission> mission =
            MissionManager::Instance()->GetMission(Mission::Type::Dark).lock();
        if (mission.get() != 0) {
            mission->AddCount(1, Mission::Counter::Success);
        }
    }
    m_missionTarget.reset();
    m_state = STATE_DESTROYED;
}

void EggFleet::ShowDestruction() {
    if (m_holder->m_params.kind == FleetHolderParams::KIND_BATTLE) {
        m_particleCtrl.reset();
        m_model->DeleteAllModels();
        m_model->CreateModel(5, 0);
        m_model->SetupMotion(0);
        m_model->RequestMotion(0);
        UpdateModelMatrix();
        m_flags.Set(FLAG_RESTART_PARTICLES);
        m_model->DisableCollision(m_holder->m_params.kind, -1);
    } else {
        m_model->Hide();
        m_model->DisableCollision(m_holder->m_params.kind, -1);
        m_particleCtrl.reset();
        m_particleCtrl = CreateGadgetParticleCtrl();

        {
            WeakGadgetParticleCtrl weakParticleCtrl;
            weakParticleCtrl.ptr = m_particleCtrl;
            m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
        }
        m_particleCtrl->Play(9);
    }
    m_target.reset();
}

bool EggFleet::IsCannonDestroyed(u32 index) {
    if (!m_destroyedCannons.empty()) {
        for (std::vector<u32>::iterator it = m_destroyedCannons.begin();
             it != m_destroyedCannons.end(); ++it) {
            if (*it == index) {
                return true;
            }
        }
    }
    return false;
}

void EggFleet::AddDestroyedCannon(u32 index) {
    m_destroyedCannons.push_back(index);
}

void EggFleet::RemoveCannon(u32 index) {
    for (std::vector<boost::shared_ptr<EggCannon> >::iterator it = m_cannons.begin();
         it != m_cannons.end(); ++it) {
        if (index == (*it)->m_index) {
            (*it)->Destroy();
            m_cannons.erase(it);
            break;
        }
    }
}

void EggFleet::DrawDebug() {
    Vector3 position;
    Angle3 rotation;
    m_owner->GetPosition(&position);
    m_owner->GetRotation(&rotation);
    DrawDebugCylinder(position, m_holder->m_params.rangeHeight, m_holder->m_params.rangeR,
                      Angle3(0.5f * g_pi, 0.0f, 0.0f), ROTATE_ORDER_XYZ);

    Vector3 direction(0.0f, 0.0f, 1.0f);
    direction = RotateZ(direction, rotation.z);
    direction = RotateX(direction, rotation.x);
    direction = RotateY(direction, rotation.y);
    direction *= m_holder->m_params.moveLength;
    Line line(position, position + direction);
    DrawDebugLine(line, 5.0f, g_defaultDebugColor);
}

const char *FleetHolder::s_name = "FleetHolder";

FleetHolder::FleetHolder(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    ReadOwner(owner);
}

FleetHolder::~FleetHolder() {}

void FleetHolder::Initialize() {
    RequestResource("EGGFLEET.BIN", REQUEST_BIN);
}

void FleetHolder::Finalize() {}

void FleetHolder::Create(SetAdapter *owner) {
    FleetHolder *holder =
        new FleetHolder(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
    holder->CreateFleet(owner);
}

void FleetHolder::CreateFleet(SetAdapter *owner) {
    m_fleet = boost::shared_ptr<EggFleet>(new EggFleet(this, owner));
}

void FleetHolder::UpdateBody(float dt) {
    if (m_fleet.get() != 0) {
        m_fleet->Update(dt);
    }
}

void FleetHolder::ResetFromOwner(SetAdapter *owner) {
    FleetHolderParams previous = m_params;
    ReadOwner(owner);
    if (previous.kind != m_params.kind) {
        CreateFleet(owner);
    }
    m_fleet->ResetFromOwner();
}

void FleetHolder::ReadOwner(SetAdapter *owner) {
    owner->GetParams(&m_params, sizeof(m_params));
    m_params.rangeR = MetersToUnits(m_params.rangeR);
    m_params.rangeHeight = 0.5f * MetersToUnits(m_params.rangeHeight);
    m_params.moveLength = MetersToUnits(m_params.moveLength);
    m_params.moveSpeed = MetersToUnits(m_params.moveSpeed);
}

const char *GetParamName(GadgetParamCursor *cursor) {
    return cursor->m_params[cursor->m_index].name;
}

void Gadget::UpdateDebug(float dt) {}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_UINT32, "0:BATTLE 1:MOTHER", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "RANGE_R m", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "RANGE_HEIGHT m", 0, 0, 0, 50.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MOVE_LENGHT m", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MOVE_SPEED m/s", 0, 0, 0, 2.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "FIRE_TIMING s", 0, 0, 0, 20.0f, 0.1f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_fleetHolderGadgetTypeInfo = {
    "EggFleet",
    FleetHolder::Initialize,
    FleetHolder::Finalize,
    FleetHolder::Create,
    0,
    0,
    0x1069,
    1,
    0,
    30,
    s_paramInfo,
};
