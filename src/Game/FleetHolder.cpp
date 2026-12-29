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
#include "Game/fn_80169BB0.h"
#include "Game/GadgetParticleCtrl.h"
#include "Game/ResourceManager.h"
#include "Game/GadgetTypeInfo.h"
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

/* The fleet configurations, one per FleetHolder kind (0: BATTLE, 1: MOTHER), and the tuning values
 * they and the cannons use (names inferred from their use). */
static const float s_battleFleetHealth = 80.0f;
static const float s_motherShipHealth = 120.0f;
static const float s_battleFleetHeight = MetersToUnits(50.0f);
static const float s_motherShipHeight = MetersToUnits(125.0f);
static Vector3 s_battleFleetTargetOffset(0.0f, 200.0f, -600.0f);
static Vector3 s_motherShipTargetOffset(0.0f, -200.0f, -1400.0f);
static const float s_battleFleetDistance =
    MetersToUnits(100.0f) + std::fabs(s_battleFleetTargetOffset.z);
static const float s_motherShipDistance =
    MetersToUnits(100.0f) + std::fabs(s_motherShipTargetOffset.z);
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

static UnkFleetConfig_80522CC8 s_battleFleetConfig = {
    &s_battleFleetHealth,
    s_battleFleetHeight,
    3,
    s_battleFleetBaseFrames,
    s_battleFleetCannonEmitters,
    1,
    5,
    SCORE_CANYON_EGG_BATTLE_FLEET,
    SE_Z3070_EGSHIPCRUISE,
    SE_Z3071_EGSHIPFIRE,
    SE_Z3072_EGSHIPEXPLOSION,
    &s_battleFleetTargetOffset,
    s_battleFleetDistance,
    0,
};
static UnkFleetConfig_80522CC8 s_motherShipConfig = {
    &s_motherShipHealth,
    s_motherShipHeight,
    8,
    s_motherShipBaseFrames,
    s_motherShipCannonEmitters,
    0,
    -2,
    SCORE_CANYON_EGG_MOTHER_FLEET,
    SE_Z3070_EGSHIPCRUISE,
    SE_Z3071_EGSHIPFIRE,
    SE_Z3072_EGSHIPEXPLOSION,
    &s_motherShipTargetOffset,
    s_motherShipDistance,
    1,
};
UnkFleetConfig_80522CC8 lbl_80522CC8[] = {s_battleFleetConfig, s_motherShipConfig};

const char *EggCannonBullet::s_name = "EggCannonBullet";

EggCannonBullet::EggCannonBullet(Task *parent, const Vector3 &start, const Vector3 &direction,
                                 const Vector3 &target)
    : Task(parent), m_state(0), m_targetPosition(target), m_direction(direction), m_distance(0.0f),
      m_spin(0.0f) {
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
            probe->UnkSlot20(0x100100, -1);
        }
        boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack =
            m_model->CreateAttack("CannonBulletColli").lock();
        if (attack) {
            attack->SetDamageCallback(
                ATTACK_LEVEL_1, AttackCallback(boost::bind(&EggCannonBullet::OnDamage, this, _1)));
        }
    }

    m_target = fn_801E7128(boost::weak_ptr<CharInfo>(m_charInfo), 0x2800);
    m_target->SetFlags(1);
    UpdateModelMatrix();

    m_particleCtrl = CreateGadgetParticleCtrl();
    {
        WeakGadgetParticleCtrl weakParticleCtrl;
        weakParticleCtrl.ptr = m_particleCtrl;
        m_model->ForAllParts(AddPartToParticleCtrl, &weakParticleCtrl);
        m_particleCtrl->Play(-1);
        m_particleCtrl->PlayRefExternal(-1);
    }
}

EggCannonBullet::~EggCannonBullet() {}

void EggCannonBullet::Update(float dt) {
    switch (m_state) {
    case 0: {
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
            m_state = 1;
        }
        m_spin += dt * DegreesToRadians(720.0f);
        break;
    }
    case 1:
        m_charInfo->m_velocity = m_direction * (s_bulletSpeed * dt);
        m_spin += dt * DegreesToRadians(720.0f);
        break;
    case 2:
        m_model->DisableCollisionSetting("CannonBulletColli");
        fn_801DD0BC(&m_charInfo->m_position, 1, 7, 3.0f);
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
        m_state = 2;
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
                m_state = 2;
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
        fn_800CCE38(m_target.get(), m_charInfo->m_position);
    }
}

void EggCannonBullet::OnCollision(ColliDetectArgs &args) {
    if (m_state != 2) {
        m_state = 2;
    }
}

void EggCannonBullet::OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_DESTROYED;
    if (m_state != 2) {
        m_state = 2;
    }
}

/* Matching workaround: stands in for a function that the linker removed. The compiler creates a
 * function's constants when it generates the function, and it generates a file's last function
 * first. 100.0f (USA (GUPE8P) 0x805F3140) stands between the 180.0f of EggCannon::fn_800CE900 and
 * the 150.0f of EggCannonBullet::Update, but the only code left that reads it is the static
 * initialiser (s_muzzleDistance), which is generated last. So a function between those two used it.
 * The E3 2005 prototype (G9SJ8P) has the constant at the same place (0x805BD490) and lacks the
 * function as well. Whose function it was and what it did is not known. Revisit if a build that
 * keeps it turns up. */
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

    m_target = fn_801E7128(boost::weak_ptr<CharInfo>(m_baseInfo), 0x2800);
    m_target->SetFlags(1);

    fn_800CEBE8();
    fn_800CEA8C();
    fn_800CE9E8();
    fn_800CE858();
}

EggCannon::~EggCannon() {}

void EggCannon::fn_800CECCC(float dt) {
    boost::shared_ptr<CharInfo> player =
        PlayerManager::Instance()->GetNearestPlayer(&m_baseInfo->m_position).lock();

    fn_800CEBE8();
    if (player) {
        fn_800CEB20(player, dt);
    }
    fn_800CEA8C();
    fn_800CE9E8();
    if (player) {
        fn_800CE900(player, dt);
    }
    fn_800CE858();
    m_baseModel->Update(dt);
    m_barrelModel->Update(dt);

    if (m_fleet->field_0x38.Test(3)) {
        if (g_gameState.clock.stageFrameCount & 2) {
            m_baseModel->Hide();
            m_barrelModel->Hide();
        } else {
            m_baseModel->Show();
            m_barrelModel->Show();
        }
    } else if (m_fleet->field_0x38.Test(4)) {
        m_baseModel->Show();
        m_barrelModel->Show();
    }

    if (field_0x8.Test(0)) {
        Vector3 direction(0.0f, 1.0f, 0.0f);
        direction = m_barrelMatrix * direction;
        direction = direction - m_barrelInfo->m_position;
        direction.Normalize();
        Vector3 start(m_barrelInfo->m_position + direction * s_muzzleDistance);
        new EggCannonBullet(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), start,
                            direction, player->m_position);
        AudioManager::Instance()->Play(m_fleet->field_0x0->m_fireSoundId, &m_barrelInfo->m_position,
                                       0, SE_OPTION_POSITION);
        field_0x8.Reset(0);
    }
}

void EggCannon::fn_800CEC68() {
    fn_800CEBE8();
    fn_800CEA8C();
    fn_800CE9E8();
    fn_800CE858();
    m_baseModel->UpdateMotion();
    m_baseModel->DrawDebug();
    m_barrelModel->UpdateMotion();
    m_barrelModel->DrawDebug();
}

void EggCannon::fn_800CEBE8() {
    if (m_baseModel) {
        int frame = m_fleet->field_0x0->m_baseFrames[m_index];
        fn_80169EF0(&m_baseMatrix, m_fleet->field_0x14, m_fleet->field_0x4->m_params.kind, frame);
    }
}

void EggCannon::fn_800CEB20(boost::shared_ptr<CharInfo> player, float dt) {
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

void EggCannon::fn_800CEA8C() {
    if (m_baseModel) {
        Matrix34 yaw(g_identityMatrix);
        yaw.RotateY(m_yaw);
        m_baseMatrix = m_baseMatrix * yaw;
        GetMatrixTranslation(&m_baseInfo->m_position, &m_baseMatrix);
        GetRotYXZ(&m_baseInfo->m_rotation, &m_baseMatrix);
        m_baseModel->SetMatrix(&m_baseMatrix);
    }
}

void EggCannon::fn_800CE9E8() {
    if (m_barrelModel) {
        fn_80169EF0(&m_barrelMatrix, m_baseModel, 2, 0xFDF60);
    }
}

void EggCannon::fn_800CE900(boost::shared_ptr<CharInfo> player, float dt) {
    Matrix34 inverse(m_barrelMatrix.Inverse());
    Vector3 direction(inverse * player->m_position);
    Vector3 up(0.0f, 1.0f, 0.0f);
    direction.x = 0.0f;
    direction.Normalize();
    /* Unused: the original computes this cross product too (USA (GUPE8P) 0x800CE978) but the
     * pitch is not signed, unlike the yaw in fn_800CEB20. */
    Vector3 side(Cross(up, direction));
    m_pitch = AngleBetween(&up, &direction);
    m_pitch = Clamp(m_pitch, DegreesToRadians(0.0f), DegreesToRadians(60.0f));
}

void EggCannon::fn_800CE858() {
    if (m_barrelModel) {
        Matrix34 pitch(g_identityMatrix);
        pitch.RotateX(m_pitch);
        m_barrelMatrix = m_barrelMatrix * pitch;
        GetMatrixTranslation(&m_barrelInfo->m_position, &m_barrelMatrix);
        GetRotYXZ(&m_barrelInfo->m_rotation, &m_barrelMatrix);
        m_barrelModel->SetMatrix(&m_barrelMatrix);
    }
    if (m_target) {
        fn_800CCE38(m_target.get(), m_barrelInfo->m_position);
    }
}

void EggCannon::fn_800CE6BC() {
    if (!m_fleet->field_0x38.Test(1)) {
        if (m_fleet->m_particleCtrl) {
            m_fleet->m_particleCtrl->PlayRefExternal(m_fleet->field_0x0->m_cannonEmitters[m_index]);
        }
        fn_8034DF48(8, -2);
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
    EggFleetData *data = dynamic_cast<EggFleetData *>(m_fleet->field_0x8->m_adapterState);
    data->m_cannonHealth[m_index] -= param.m_damage;
    param.m_result = ATTACK_RESULT_DAMAGED;
    if (data->m_cannonHealth[m_index] < 0.0001f) {
        if (!m_fleet->fn_800CC39C(m_index)) {
            m_fleet->DamageCallback(12.0f, GetAttacker(param));
            m_fleet->fn_800CC330(m_index);
        }
        param.m_result = ATTACK_RESULT_DESTROYED;
    }
}

EggFleet::EggFleet(FleetHolder *holder, SetAdapter *owner)
    : field_0x4(holder), field_0x8(owner), field_0x34(0), field_0x3C(0.0f), field_0x44(0.0f) {
    field_0x0 = &lbl_80522CC8[field_0x4->m_params.kind];
    field_0xC = CreateGadgetCharInfo(CharInfo::ID_EGG_FLEET, CharInfo::CATEGORY_GADGET);
    field_0xC->m_rotateOrder = ROTATE_ORDER_YXZ;
    fn_800CCE5C(owner);
    if (owner->m_adapterState == 0) {
        EggFleetData *data = new EggFleetData;
        owner->SetState(data);
        data->m_health = *field_0x0->m_health;
        for (u32 i = 0; i < field_0x0->m_cannonCount; i++) {
            data->m_cannonHealth[i] = 4.0f;
        }
    }

    field_0x14 = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "EGGFLEET.BIN");
    field_0x14->CreateModel(field_0x4->m_params.kind, 0);
    field_0x14->EnableCollisionSetting(field_0x4->m_params.kind,
                                       boost::weak_ptr<CharInfo>(field_0xC));
    {
        boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack =
            field_0x14->CreateAttack(field_0x4->m_params.kind).lock();
        if (attack) {
            attack->m_attackEnabled = false;
            attack->m_damageEnabled = true;
            attack->m_damageCallback = AttackCallback(boost::bind(&EggFleet::OnDamage, this, _1));
        }
    }

    field_0x24 = fn_801E72DC(0x800);
    field_0x24->SetFlags(1);
    field_0x2C = GiMissionTarget::Create(Mission::Type::Dark, field_0x0->m_targetUpsideDown);
    field_0x2C->SetFarDistance(field_0x0->m_targetFarDistance);
    field_0x2C->SetVisible(true);
    fn_800CCCF8();

    m_particleCtrl = CreateGadgetParticleCtrl();
    {
        WeakGadgetParticleCtrl weakParticleCtrl;
        weakParticleCtrl.ptr = m_particleCtrl;
        field_0x14->ForAllParts(AddPartToParticleCtrl, &weakParticleCtrl);
        if (field_0x0->field_0x14) {
            m_particleCtrl->PlayRefExternal(field_0x0->field_0x18);
        }
    }

    field_0x48.clear();
    field_0x54.clear();
    field_0x48.reserve(field_0x0->m_cannonCount);
    field_0x54.reserve(field_0x0->m_cannonCount);
    for (u32 i = 0; i < field_0x0->m_cannonCount; i++) {
        field_0x48.push_back(boost::shared_ptr<EggCannon>(new EggCannon(i, this)));
    }
}

EggFleet::~EggFleet() {
    field_0x60.Stop();
}

void EggFleet::fn_800CCF30(float dt) {
    if (!field_0x54.empty()) {
        for (std::vector<u32>::iterator it = field_0x54.begin(); it != field_0x54.end(); ++it) {
            fn_800CC260(*it);
        }
        field_0x54.clear();
    }

    switch (field_0x34) {
    case 0:
        if (field_0x38.Test(0)) {
            field_0x60 = PlayLoop(field_0x0->m_soundId, this);
            field_0x40 = field_0x4->m_params.fireTiming;
            field_0x34 = 1;
            field_0x38.Reset(0);
        }
        break;
    case 1:
        if (field_0x38.Test(1)) {
            fn_800CC814();
            fn_800CC4C4();
            field_0x38.Reset(1);
        }
        break;
    case 2:
        if (field_0x38.Test(2)) {
            m_particleCtrl = CreateGadgetParticleCtrl();

            WeakGadgetParticleCtrl weakParticleCtrl;
            weakParticleCtrl.ptr = m_particleCtrl;
            field_0x14->ForAllParts(AddPartToParticleCtrl, &weakParticleCtrl);
            m_particleCtrl->Play(-1);
            m_particleCtrl->PlayRefExternal(-1);
            field_0x38.Reset(2);
        }
        break;
    }

    switch (field_0x34) {
    case 0:
        if (fn_800CCBBC()) {
            field_0x38.Set(0);
        }
        break;
    case 1:
        if (field_0x3C < field_0x4->m_params.moveLength) {
            Vector3 direction(0.0f, 0.0f, 1.0f);
            float step = dt * field_0x4->m_params.moveSpeed;
            field_0x3C += step;
            float excess = field_0x3C;
            if (excess > field_0x4->m_params.moveLength) {
                excess -= field_0x4->m_params.moveLength;
                step -= excess;
                field_0x3C = field_0x4->m_params.moveLength;
            }
            direction = RotateZ(direction, field_0xC->m_rotation.z);
            direction = RotateX(direction, field_0xC->m_rotation.x);
            direction = RotateY(direction, field_0xC->m_rotation.y);
            direction *= step;
            field_0xC->m_position += direction;
        }
        if (!field_0x48.empty()) {
            field_0x40 -= dt;
            if (field_0x40 < 0.0f) {
                u32 index = RandomInt(field_0x48.size());
                field_0x48.at(index)->Fire();
                field_0x40 = field_0x4->m_params.fireTiming;
            }
        }
        break;
    case 2:
        if (field_0x4->m_params.kind == 0) {
            boost::shared_ptr<_stMtnPlayWork> work = field_0x14->GetMotionPlayWork(0).lock();
            if (work && stMtnControlWorkFlag(work.get(), 0, 3, ST_MTN_FLAG_CTRL_READ)) {
                field_0x4->Finish();
            }
        }
        break;
    }

    fn_800CCCF8();
    field_0x14->Update(dt);
    if (m_particleCtrl) {
        m_particleCtrl->Update(dt);
    }
    if (field_0x38.Test(3)) {
        field_0x44 -= dt;
        if (field_0x44 < 0.0f) {
            field_0x14->Show();
            field_0x38.Set(4);
            field_0x38.Reset(3);
        } else if (g_gameState.clock.stageFrameCount & 2) {
            field_0x14->Hide();
        } else {
            field_0x14->Show();
        }
    } else {
        field_0x38.Reset(4);
    }
    for (std::vector<boost::shared_ptr<EggCannon> >::iterator it = field_0x48.begin();
         it != field_0x48.end(); ++it) {
        (*it)->fn_800CECCC(dt);
    }
}

void EggFleet::fn_800CCEB4() {
    fn_800CCE5C(field_0x8);
    fn_800CCCF8();
    field_0x14->UpdateMotion();
    field_0x14->DrawDebug();
    fn_800CC130();
    for (std::vector<boost::shared_ptr<EggCannon> >::iterator it = field_0x48.begin();
         it != field_0x48.end(); ++it) {
        (*it)->fn_800CEC68();
    }
}

void EggFleet::fn_800CCE5C(SetAdapter *owner) {
    owner->GetPosition(&field_0xC->m_position);
    owner->GetRotation(&field_0xC->m_rotation);
    field_0x34 = 0;
    field_0x3C = 0.0f;
}

void fn_800CCE38(Target *object, const Vector3 &position) {
    object->m_position = position;
}

void EggFleet::fn_800CCCF8() {
    Vector3 position = field_0xC->m_position;
    position.z -= field_0x0->field_0x4;

    Matrix34 matrix(g_identityMatrix);
    matrix.Translate(field_0xC->m_position);
    matrix.RotateZ(field_0xC->m_rotation.z);
    matrix.RotateX(field_0xC->m_rotation.x);
    matrix.RotateY(field_0xC->m_rotation.y);
    if (field_0x14) {
        field_0x14->SetMatrix(&matrix);
    }
    if (field_0x24) {
        fn_800CCE38(field_0x24.get(), position);
    }
    if (field_0x2C) {
        Vector3 offset = matrix.TransformDirection(*field_0x0->field_0x28);
        const Vector3 &targetPosition = offset + field_0xC->m_position;
        field_0x2C->SetPosition(targetPosition);
    }
    if (field_0x60.m_owner) {
        field_0x60.SetPosition(&position);
    }
}

bool EggFleet::fn_800CCBBC() {
    boost::shared_ptr<CharInfo> player =
        PlayerManager::Instance()->GetNearestPlayer(&field_0xC->m_position).lock();
    if (!player) {
        return false;
    }

    Vector3 center = field_0xC->m_position;
    Vector3 playerPosition = player->m_position;
    center.y = 0.0f;
    playerPosition.y = 0.0f;
    Vector3 distance = playerPosition - center;
    if (distance.Length() > field_0x4->m_params.rangeR) {
        return false;
    }
    if (player->m_position.y - field_0xC->m_position.y > field_0x4->m_params.rangeHeight) {
        return false;
    }
    return true;
}

void EggFleet::OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_DAMAGED;
    DamageCallback(param.m_damage, GetAttacker(param));
    if (field_0x38.Test(1)) {
        param.m_result = ATTACK_RESULT_DESTROYED;
    }
}

void EggFleet::DamageCallback(float damage, const boost::shared_ptr<CharInfo> &attacker) {
    if (!field_0x38.Test(1) && field_0x34 != 2) {
        EggFleetData *data = dynamic_cast<EggFleetData *>(field_0x8->m_adapterState);
        data->m_health -= damage;
        if (data->m_health < 0.0001f) {
            field_0x38.Set(1);
            field_0x38.Reset(3);
            if (attacker) {
                AddScore(attacker, field_0x0->m_scoreId);
            }
        } else {
            field_0x38.Set(3);
            field_0x44 = 0.5f;
        }
    }
}

void EggFleet::fn_800CC814() {
    field_0x60.Stop();

    Vector3 position = field_0xC->m_position;
    position.z -= field_0x0->field_0x4;
    AudioManager::Instance()->Play(field_0x0->m_destroySoundId, &position, 0, SE_OPTION_POSITION);

    for (std::vector<boost::shared_ptr<EggCannon> >::iterator it = field_0x48.begin();
         it != field_0x48.end(); ++it) {
        (*it)->fn_800CE6BC();
    }
    field_0x48.clear();

    CameraManager::Instance()->StartShake(2.0f, 1.0f, 20.0f, 0);
    fn_8034DE74(7, -2, 2.0f);
    field_0x8->DeactivateAndKeepState();

    {
        boost::shared_ptr<Mission::Mission> mission =
            MissionManager::Instance()->GetMission(Mission::Type::Dark).lock();
        if (mission.get() != 0) {
            mission->AddCount(1, Mission::Counter::Success);
        }
    }
    field_0x2C.reset();
    field_0x34 = 2;
}

void EggFleet::fn_800CC4C4() {
    if (field_0x4->m_params.kind == 0) {
        m_particleCtrl.reset();
        field_0x14->DeleteAllModels();
        field_0x14->CreateModel(5, 0);
        field_0x14->SetupMotion(0);
        field_0x14->RequestMotion(0);
        fn_800CCCF8();
        field_0x38.Set(2);
        field_0x14->DisableCollision(field_0x4->m_params.kind, -1);
    } else {
        field_0x14->Hide();
        field_0x14->DisableCollision(field_0x4->m_params.kind, -1);
        m_particleCtrl.reset();
        m_particleCtrl = CreateGadgetParticleCtrl();

        {
            WeakGadgetParticleCtrl weakParticleCtrl;
            weakParticleCtrl.ptr = m_particleCtrl;
            field_0x14->ForAllParts(AddPartToParticleCtrl, &weakParticleCtrl);
        }
        m_particleCtrl->Play(9);
    }
    field_0x24.reset();
}

bool EggFleet::fn_800CC39C(u32 index) {
    if (!field_0x54.empty()) {
        for (std::vector<u32>::iterator it = field_0x54.begin(); it != field_0x54.end(); ++it) {
            if (*it == index) {
                return true;
            }
        }
    }
    return false;
}

void EggFleet::fn_800CC330(u32 index) {
    field_0x54.push_back(index);
}

void EggFleet::fn_800CC260(u32 index) {
    for (std::vector<boost::shared_ptr<EggCannon> >::iterator it = field_0x48.begin();
         it != field_0x48.end(); ++it) {
        if (index == (*it)->m_index) {
            (*it)->fn_800CE6BC();
            field_0x48.erase(it);
            break;
        }
    }
}

void EggFleet::fn_800CC130() {
    Vector3 position;
    Angle3 rotation;
    field_0x8->GetPosition(&position);
    field_0x8->GetRotation(&rotation);
    DrawDebugCylinder(position, Angle3(0.5f * g_pi, 0.0f, 0.0f), ROTATE_ORDER_XYZ,
                      field_0x4->m_params.rangeHeight, field_0x4->m_params.rangeR);

    Vector3 direction(0.0f, 0.0f, 1.0f);
    direction = RotateZ(direction, rotation.z);
    direction = RotateX(direction, rotation.x);
    direction = RotateY(direction, rotation.y);
    direction *= field_0x4->m_params.moveLength;
    Line line(position, position + direction);
    DrawDebugLine(line, g_defaultDebugColor, 5.0f);
}

const char *FleetHolder::s_name = "FleetHolder";

FleetHolder::FleetHolder(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    fn_800CBC38(owner);
}

FleetHolder::~FleetHolder() {}

void FleetHolder::Initialize() {
    RequestResource("EGGFLEET.BIN", REQUEST_BIN);
}

void FleetHolder::Finalize() {}

void FleetHolder::Create(SetAdapter *owner) {
    FleetHolder *holder =
        new FleetHolder(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
    holder->fn_800CBD58(owner);
}

void FleetHolder::fn_800CBD58(SetAdapter *owner) {
    field_0x30 = boost::shared_ptr<EggFleet>(new EggFleet(this, owner));
}

void FleetHolder::UpdateBody(float dt) {
    if (field_0x30.get() != 0) {
        field_0x30->fn_800CCF30(dt);
    }
}

void FleetHolder::ResetFromOwner(SetAdapter *owner) {
    FleetHolderParams previous = m_params;
    fn_800CBC38(owner);
    if (previous.kind != m_params.kind) {
        fn_800CBD58(owner);
    }
    field_0x30->fn_800CCEB4();
}

void FleetHolder::fn_800CBC38(SetAdapter *owner) {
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
