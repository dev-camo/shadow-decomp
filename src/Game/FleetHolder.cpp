/* FleetHolder (class name from RTTI); original filename unknown. */
/* Matching workaround: CharaColliBaseCharInfo.h and TNumEdit.h are included for the RTTI data that
 * their never-called stand-in functions emit (see TNumEdit.h). CharaColliBaseCharInfo.h comes
 * first, in the order the names appear at the start of the unit's .rodata (USA (GUPE8P)
 * 0x804B6744 SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo, then CharaColliBase, then
 * the TNumEdit names at 0x804B67B4). Revisit when the original inline functions behind that data
 * are found. */
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/TNumEdit.h"
#include "Game/FleetHolder.h"
#include "Game/EggFleet.h"
#include "Game/GadgetModelInfo.h"
#include "Game/MinMax.h"
#include "Game/Target.h"
#include "Game/RangeBase.h"
#include "Game/fn_8004962C.h"
#include "Game/CommonBomb.h"
#include "Game/UnkSphere_80021C04.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/AttackCallback.h"
#include "boost/weak_ptr.hpp"
#include "boost/function.hpp"
#include "boost/bind.hpp"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkManager_8006D6A8.h"
#include "Game/UnkManager_80009548.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/Mission.h"
#include "Game/fn_804157E8_motion_control.h"
#include "Game/fn_8040_random.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkGadgetOwner_800C9CD0.h"
#include "Game/CharaColliAttack.h"
#include "Game/PlayerManage.h"
#include "Game/GiMissionTarget.h"
#include "Game/fn_80169BB0.h"
#include "Game/GadgetParticleCtrl.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkEffectParams_8015F0B8.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/UnkParamCursor_800CBC20.h"
#include "Game/fn_8006_resource_list.h"
#include "Game/AngleConversion.h"
#include "Game/DebugDisp.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/UnkManager_80074194.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/UnkTaskManager_8001C4F8.h"

using Sonicteam::System::Geometry::Line;

/* The base gadget's per-frame hook does nothing. */
void Gadget::fn_800CBC1C(float dt) {}

const char *fn_800CBC20(UnkParamCursor_800CBC20 *cursor) {
    return cursor->m_params[cursor->m_index].name;
}

/* The fleet configurations, one per FleetHolder kind (0: BATTLE, 1: MOTHER), and the tuning values
 * they and the cannons use (names inferred from their use).
 * Matching workaround: UnkStartupFloat_800E2570 stands in for the original type of the floats
 * that the static initialiser (USA (GUPE8P) 0x800D202C) stores into .sbss. */
static const float s_battleFleetHealth = 80.0f;
static const float s_motherShipHealth = 120.0f;
static UnkStartupFloat_800E2570 s_battleFleetHeight(500.0f);
static UnkStartupFloat_800E2570 s_motherShipHeight(1250.0f);
static Fn8040Vector3 s_battleFleetTargetOffset(0.0f, 200.0f, -600.0f);
static Fn8040Vector3 s_motherShipTargetOffset(0.0f, -200.0f, -1400.0f);
static UnkStartupFloat_800E2570 s_battleFleetDistance(1000.0f +
                                                      fn_8000A980(s_battleFleetTargetOffset.z));
static UnkStartupFloat_800E2570 s_motherShipDistance(1000.0f +
                                                     fn_8000A980(s_motherShipTargetOffset.z));
static UnkStartupFloat_800E2570 s_muzzleDistance(100.0f);
static UnkStartupFloat_800E2570 s_bulletRadius(15.0f);
static UnkStartupFloat_800E2570 s_bulletSpeed(250.0f);
static UnkStartupFloat_800E2570 s_bulletHomingRange(10.0f);
static UnkStartupFloat_800E2570 s_bulletMaxDistance(10000.0f);

static const int s_battleFleetBaseFrames[] = {0xFDF5C, 0xFDF5D, 0xFDF5E};
static const int s_battleFleetCannonIds[] = {1, 2, 3};
static const int s_motherShipBaseFrames[] = {0xFDF62, 0xFDF63, 0xFDF64, 0xFDF65,
                                             0xFDF66, 0xFDF67, 0xFDF68, 0xFDF69};
static const int s_motherShipCannonIds[] = {1, 2, 3, 4, 5, 6, 7, 8};

static UnkFleetConfig_80522CC8 s_battleFleetConfig = {
    &s_battleFleetHealth,
    s_battleFleetHeight.value,
    3,
    s_battleFleetBaseFrames,
    s_battleFleetCannonIds,
    1,
    5,
    0x43,
    0x7346,
    0x7347,
    0x7348,
    &s_battleFleetTargetOffset,
    s_battleFleetDistance.value,
    0,
};
static UnkFleetConfig_80522CC8 s_motherShipConfig = {
    &s_motherShipHealth,
    s_motherShipHeight.value,
    8,
    s_motherShipBaseFrames,
    s_motherShipCannonIds,
    0,
    -2,
    0x44,
    0x7346,
    0x7347,
    0x7348,
    &s_motherShipTargetOffset,
    s_motherShipDistance.value,
    0,
};
UnkFleetConfig_80522CC8 lbl_80522CC8[] = {s_battleFleetConfig, s_motherShipConfig};

const char *FleetHolder::s_name = "FleetHolder";

FleetHolder::FleetHolder(Task *parent, UnkGadgetOwner_800C9CD0 *owner) : Gadget(parent, owner) {
    m_name = s_name;
    fn_800CBC38(owner);
}

FleetHolder::~FleetHolder() {}

extern "C" void fn_800CC030(void) {
    fn_8006B474("EGGFLEET.BIN", 1);
}

extern "C" void fn_800CC02C(void) {}

void FleetHolder::Create(UnkGadgetOwner_800C9CD0 *owner) {
    FleetHolder *holder = new FleetHolder(UnkTaskManager_8001C4F8::Instance()->GetLayer(11), owner);
    holder->fn_800CBD58(owner);
}

void FleetHolder::fn_800CBD58(UnkGadgetOwner_800C9CD0 *owner) {
    field_0x30 = boost::shared_ptr<EggFleet>(new EggFleet(this, owner));
}

void FleetHolder::UpdateBody(float dt) {
    if (field_0x30.get() != 0) {
        field_0x30->fn_800CCF30(dt);
    }
}

void FleetHolder::ResetFromOwner(UnkGadgetOwner_800C9CD0 *owner) {
    FleetHolderParams previous = m_params;
    fn_800CBC38(owner);
    if (previous.kind != m_params.kind) {
        fn_800CBD58(owner);
    }
    field_0x30->fn_800CCEB4();
}

void FleetHolder::fn_800CBC38(UnkGadgetOwner_800C9CD0 *owner) {
    fn_800C9DBC(owner, &m_params, sizeof(m_params));
    m_params.rangeR = 10.0f * m_params.rangeR;
    m_params.rangeHeight = 0.5f * (10.0f * m_params.rangeHeight);
    m_params.moveLength = 10.0f * m_params.moveLength;
    m_params.moveSpeed = 10.0f * m_params.moveSpeed;
}

static GadgetParamInfo s_paramInfo[] = {
    {2, "0:BATTLE 1:MOTHER", 0, 0, 1, 0.0f, 0.0f, 0.0f, fn_800CBC20, 0},
    {4, "RANGE_R m", 0, 0, 0, 100.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "RANGE_HEIGHT m", 0, 0, 0, 50.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "MOVE_LENGHT m", 0, 0, 0, 0.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "MOVE_SPEED m/s", 0, 0, 0, 2.0f, 0.0f, 65536.0f, fn_800CBC20, 0},
    {4, "FIRE_TIMING s", 0, 0, 0, 20.0f, 0.1f, 65536.0f, fn_800CBC20, 0},
    {0},
};

GadgetTypeInfo lbl_80522E90 = {
    "EggFleet", fn_800CC030, fn_800CC02C, FleetHolder::Create, 0, 0, 0x1069, 1, 0, 30, s_paramInfo,
};

EggFleet::EggFleet(FleetHolder *holder, UnkGadgetOwner_800C9CD0 *owner)
    : field_0x4(holder), field_0x8(owner), field_0x34(0), field_0x3C(0.0f), field_0x44(0.0f) {
    field_0x0 = &lbl_80522CC8[field_0x4->m_params.kind];
    field_0xC = fn_8015CD90(48, 4);
    field_0xC->field_0x30 = 1;
    fn_800CCE5C(owner);
    if (owner->m_adapterState == 0) {
        EggFleetData *data = new EggFleetData;
        fn_800C9930(owner, data);
        data->m_health = *field_0x0->m_health;
        for (u32 i = 0; i < field_0x0->m_cannonCount; i++) {
            data->m_cannonHealth[i] = 4.0f;
        }
    }

    field_0x14 = fn_8015F800(RESOURCE_STAGE_GADGET, "EGGFLEET.BIN");
    field_0x14->fn_80162A68(field_0x4->m_params.kind, 0);
    field_0x14->fn_80161FC8(field_0x4->m_params.kind, boost::weak_ptr<CharInfo>(field_0xC));
    {
        boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack =
            field_0x14->fn_80161428(field_0x4->m_params.kind).lock();
        if (attack) {
            attack->field_0x54 = 0;
            attack->field_0x55 = 1;
            attack->field_0x1C = AttackCallback(boost::bind(&EggFleet::fn_800CCB48, this, _1));
        }
    }

    field_0x24 = fn_801E72DC(0x800);
    field_0x24->SetFlags(1);
    field_0x2C = fn_802B4254(MISSION_DARK, field_0x0->m_targetUpsideDown);
    fn_802B4498(field_0x2C.get(), field_0x0->m_targetFarDistance);
    fn_802B4510(field_0x2C.get(), 1);
    fn_800CCCF8();

    field_0x1C = fn_80166AF4();
    {
        UnkWeakHolder_800CC6C8 weakTarget;
        weakTarget.ptr = field_0x1C;
        field_0x14->fn_8015FA78(fn_80169D00, &weakTarget);
        if (field_0x0->field_0x14) {
            field_0x1C->fn_80167010(field_0x0->field_0x18);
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

void EggFleet::fn_800CC130() {
    Fn8040Vector3 position;
    UnkRotation3 rotation(0.0f, 0.0f, 0.0f);
    fn_800C9F14(field_0x8, &position);
    fn_800C9ED4(field_0x8, &rotation);
    fn_802E0C60(position, UnkRotation3(0.5f * lbl_805FAD38, 0.0f, 0.0f), 0,
                field_0x4->m_params.rangeHeight, field_0x4->m_params.rangeR);

    Fn8040Vector3 direction(0.0f, 0.0f, 1.0f);
    direction = fn_8040D044(direction, rotation.z);
    direction = fn_8040D118(direction, rotation.x);
    direction = fn_8040D0AC(direction, rotation.y);
    direction *= field_0x4->m_params.moveLength;
    Line line(position, position + direction);
    fn_802E0AA0(line, lbl_805F06D8, 5.0f);
}

EggCannon::EggCannon(u32 index, EggFleet *fleet)
    : m_index(index), m_fleet(fleet), m_yaw(0.0f), m_pitch(0.0f) {
    m_baseInfo = fn_8015CD90(49, 4);
    m_baseInfo->field_0x30 = 1;
    m_barrelInfo = fn_8015CD90(49, 4);
    m_barrelInfo->field_0x30 = 1;

    m_baseModel = fn_8015F800(RESOURCE_STAGE_GADGET, "EGGFLEET.BIN");
    m_baseModel->fn_801629D8("CannonBase", 0);
    m_barrelModel = fn_8015F800(RESOURCE_STAGE_GADGET, "EGGFLEET.BIN");
    m_barrelModel->fn_801629D8("CannonBarrel", 0);

    m_baseModel->fn_80161F08("CannonBaseColli", boost::weak_ptr<CharInfo>(m_baseInfo));
    m_barrelModel->fn_80161F08("CannonBarrelColli", boost::weak_ptr<CharInfo>(m_barrelInfo));

    {
        boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> baseAttack =
            m_baseModel->fn_80161334("CannonBaseColli").lock();
        boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> barrelAttack =
            m_barrelModel->fn_80161334("CannonBarrelColli").lock();
        if (baseAttack) {
            baseAttack->field_0x54 = 0;
            baseAttack->field_0x55 = 1;
            baseAttack->field_0x1C = AttackCallback(boost::bind(&EggCannon::fn_800CE5E4, this, _1));
        }
        if (barrelAttack) {
            barrelAttack->field_0x54 = 0;
            barrelAttack->field_0x55 = 1;
            barrelAttack->field_0x1C =
                AttackCallback(boost::bind(&EggCannon::fn_800CE5E4, this, _1));
        }
    }

    m_target = fn_801E7128(boost::weak_ptr<CharInfo>(m_baseInfo), 0x2800);
    m_target->SetFlags(1);

    fn_800CEBE8();
    fn_800CEA8C();
    fn_800CE9E8();
    fn_800CE858();
}

void EggCannon::fn_800CE5E4(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
    EggFleetData *data = dynamic_cast<EggFleetData *>(m_fleet->field_0x8->m_adapterState);
    data->m_cannonHealth[m_index] -= param.field_0x50;
    param.field_0x54 = 1;
    if (data->m_cannonHealth[m_index] < 0.0001f) {
        if (!m_fleet->fn_800CC39C(m_index)) {
            m_fleet->fn_800CCA64(12.0f, fn_8015D570(&param));
            m_fleet->fn_800CC330(m_index);
        }
        param.field_0x54 = 3;
    }
}

const char *EggCannonBullet::s_name = "EggCannonBullet";

/* Not matching (96.3%): our build keeps the address of the file's .data section in r30 from the
 * prologue and stores the vtable through it, where the original loads the vtable's address just
 * before the store (USA (GUPE8P) 0x800D0604-0x800D0614); it also places the strings at other
 * .rodata offsets. */
EggCannonBullet::EggCannonBullet(Task *parent, const Fn8040Vector3 &start,
                                 const Fn8040Vector3 &direction, const Fn8040Vector3 &target)
    : Task(parent), m_state(0), m_targetPosition(target), m_direction(direction), m_distance(0.0f),
      m_spin(0.0f) {
    m_name = s_name;
    fn_8040CE74(&m_direction);
    m_charInfo = fn_8015CD90(49, 4);
    m_charInfo->m_position = start;
    m_charInfo->m_rotation = fn_800576CC(fn_8040F760(m_direction));

    m_model = fn_8015F800(RESOURCE_STAGE_GADGET, "EGGFLEET.BIN");
    m_model->fn_801629D8("CannonBullet", 0);
    m_model->fn_80161F08("CannonBulletColli", boost::weak_ptr<CharInfo>(m_charInfo));
    m_model->m_collisionCallback =
        ColliDetectCallback(boost::bind(&EggCannonBullet::OnCollision, this, _1));
    {
        boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> probe =
            m_model->fn_80161518("CannonBulletColli").lock();
        if (probe) {
            probe->UnkSlot20(0x100100, -1);
        }
        boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack =
            m_model->fn_80161334("CannonBulletColli").lock();
        if (attack) {
            attack->fn_80096B64(1,
                                AttackCallback(boost::bind(&EggCannonBullet::OnAttack, this, _1)));
        }
    }

    m_target = fn_801E7128(boost::weak_ptr<CharInfo>(m_charInfo), 0x2800);
    m_target->SetFlags(1);
    UpdateModelMatrix();

    m_modelTarget = fn_80166AF4();
    {
        UnkWeakHolder_800CC6C8 weakTarget;
        weakTarget.ptr = m_modelTarget;
        m_model->fn_8015FA78(fn_80169D00, &weakTarget);
        m_modelTarget->fn_80167448(-1);
        m_modelTarget->fn_80167010(-1);
    }
}

EggCannonBullet::~EggCannonBullet() {}

/* Not matching (97.7%): the original reads the probe's group (CharaColliBase::field_0x4) before it
 * gets the probe world (USA (GUPE8P) 0x800CFC5C), and builds the turn axis's copy later
 * (0x800CF9C4). */
void EggCannonBullet::Update(float dt) {
    switch (m_state) {
    case 0: {
        Fn8040Vector3 direction(m_direction);
        Fn8040Vector3 toTarget(m_targetPosition - m_charInfo->m_position);
        fn_8040CE74(&toTarget);
        fn_8040CE74(&direction);
        float angle = fn_8040F8FC(&direction, &toTarget);
        Fn8040Vector3 axis(fn_8040CFB8(direction, toTarget));
        float turn = dt * DegreesToRadians(150.0f);
        if (angle < turn) {
            turn = angle;
        }
        Fn8040Matrix34 rotation(fn_80049778(axis, turn));
        m_direction = rotation * m_direction;
        m_charInfo->field_0x18 = m_direction * (s_bulletSpeed.value * dt);

        Fn8040Vector3 distance(m_targetPosition - m_charInfo->m_position);
        distance.y = 0.0f;
        if (fn_8040CF50(distance) < s_bulletHomingRange.value) {
            m_state = 1;
        }
        m_spin += dt * DegreesToRadians(720.0f);
        break;
    }
    case 1:
        m_charInfo->field_0x18 = m_direction * (s_bulletSpeed.value * dt);
        m_spin += dt * DegreesToRadians(720.0f);
        break;
    case 2:
        m_model->fn_8016198C("CannonBulletColli");
        fn_801DD0BC(&m_charInfo->m_position, 1, 7, 3.0f);
        m_modelTarget->fn_80166F88();
        m_flags |= 1;
        return;
    }

    m_charInfo->m_position += m_charInfo->field_0x18;
    m_charInfo->m_rotation = fn_800576CC(fn_8040F760(m_direction));
    m_charInfo->m_rotation.z = m_spin;
    m_distance += fn_8040CF50(m_charInfo->field_0x18);
    UpdateModelMatrix();
    m_model->fn_80162FB0(dt);
    if (m_modelTarget) {
        m_modelTarget->fn_8016761C(dt);
    }
    if (m_distance > s_bulletMaxDistance.value) {
        m_state = 2;
        return;
    }

    boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> probe =
        m_model->fn_80161518("CannonBulletColli").lock();
    if (probe) {
        UnkSphere_80021C04 sphere(&m_charInfo->m_position, s_bulletRadius.value);
        Fn8040Vector3 motion(m_charInfo->field_0x18);
        boost::shared_ptr<SonicteamUSA::System::Collision::CollisionResultList> hits(fn_80021934(
            ProbeWorldSingleton::Instance(), &sphere, &motion, 3, probe->field_0x4, 0, 0, 0, 0));
        if (hits) {
            for (UnkProbeIterator_80027374 iterator = hits->fn_8001EE04();
                 iterator != hits->fn_8001EDEC(); fn_80027374(&iterator, 0)) {
                if (iterator.node->field_0xC->flags & 0x40018) {
                    continue;
                }
                boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> target =
                    fn_800587A0(&iterator.node->target).lock();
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
        Fn8040Matrix34 matrix(lbl_805E0720);
        fn_8040B59C(&matrix, m_charInfo->m_position);
        fn_8040B848(&matrix, m_charInfo->m_rotation.y);
        fn_8040B884(&matrix, m_charInfo->m_rotation.x);
        fn_8040B80C(&matrix, m_charInfo->m_rotation.z);
        m_model->fn_801633DC(&matrix);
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

void EggCannonBullet::OnAttack(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
    param.field_0x54 = 3;
    if (m_state != 2) {
        m_state = 2;
    }
}

void EggCannon::fn_800CEB20(boost::shared_ptr<CharInfo> player, float dt) {
    Fn8040Matrix34 inverse(fn_8040BEF8(&m_baseMatrix));
    Fn8040Vector3 direction(inverse * player->m_position);
    Fn8040Vector3 forward(0.0f, 0.0f, 1.0f);
    direction.y = 0.0f;
    fn_8040CE74(&direction);
    Fn8040Vector3 side(fn_8040CFB8(forward, direction));
    m_yaw = fn_8040F8FC(&forward, &direction);
    if (side.y < 0.0f) {
        m_yaw = -m_yaw;
    }
}

void EggCannon::fn_800CE900(boost::shared_ptr<CharInfo> player, float dt) {
    Fn8040Matrix34 inverse(fn_8040BEF8(&m_barrelMatrix));
    Fn8040Vector3 direction(inverse * player->m_position);
    Fn8040Vector3 up(0.0f, 1.0f, 0.0f);
    direction.x = 0.0f;
    fn_8040CE74(&direction);
    /* Unused: the original computes this cross product too (USA (GUPE8P) 0x800CE978) but the
     * pitch is not signed, unlike the yaw in fn_800CEB20. */
    Fn8040Vector3 side(fn_8040CFB8(up, direction));
    m_pitch = fn_8040F8FC(&up, &direction);
    m_pitch = Clamp(m_pitch, DegreesToRadians(0.0f), DegreesToRadians(60.0f));
}

void EggCannon::fn_800CECCC(float dt) {
    boost::shared_ptr<CharInfo> player =
        fn_800A8A7C(UnkManager_80074194::Instance(), &m_baseInfo->m_position).lock();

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
    m_baseModel->fn_80162FB0(dt);
    m_barrelModel->fn_80162FB0(dt);

    if (m_fleet->field_0x38.Test(3)) {
        if (lbl_8057D6A0.field_0x88.field_0x8 & 2) {
            m_baseModel->fn_80162790();
            m_barrelModel->fn_80162790();
        } else {
            m_baseModel->fn_8016271C();
            m_barrelModel->fn_8016271C();
        }
    } else if (m_fleet->field_0x38.Test(4)) {
        m_baseModel->fn_8016271C();
        m_barrelModel->fn_8016271C();
    }

    if (field_0x8.Test(0)) {
        Fn8040Vector3 direction(0.0f, 1.0f, 0.0f);
        direction = m_barrelMatrix * direction;
        direction = direction - m_barrelInfo->m_position;
        fn_8040CE74(&direction);
        Fn8040Vector3 start(m_barrelInfo->m_position + direction * s_muzzleDistance.value);
        new EggCannonBullet(UnkTaskManager_8001C4F8::Instance()->GetLayer(11), start, direction,
                            player->m_position);
        fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(),
                    m_fleet->field_0x0->m_fireSoundId, &m_barrelInfo->m_position, 0, 1);
        field_0x8.Reset(0);
    }
}

void EggCannon::fn_800CEC68() {
    fn_800CEBE8();
    fn_800CEA8C();
    fn_800CE9E8();
    fn_800CE858();
    m_baseModel->fn_80162EF4();
    m_baseModel->fn_8016108C();
    m_barrelModel->fn_80162EF4();
    m_barrelModel->fn_8016108C();
}

void EggCannon::fn_800CE6BC() {
    if (!m_fleet->field_0x38.Test(1)) {
        if (m_fleet->field_0x1C) {
            m_fleet->field_0x1C->fn_80167010(m_fleet->field_0x0->field_0x10[m_index]);
        }
        fn_8034DF48(8, -2);
    }

    UnkEffectParams_8015F0B8 baseEffect(m_baseInfo, 0);
    baseEffect.field_0x44 = static_cast<RpClump *>(UnkResourceManager_800122D4::Instance()->GetData(
        RESOURCE_STAGE_GADGET, "CN0402EGGCANONBASEBRK.DFF"));
    baseEffect.field_0x40 = m_baseInfo->m_position.y;
    baseEffect.field_0x34 = 1.0f;
    baseEffect.field_0x4A = 0;
    baseEffect.field_0x54 = 1;
    fn_8015D93C(&baseEffect);

    UnkEffectParams_8015F0B8 barrelEffect(m_barrelInfo, 0);
    barrelEffect.field_0x44 =
        static_cast<RpClump *>(UnkResourceManager_800122D4::Instance()->GetData(
            RESOURCE_STAGE_GADGET, "CN0402EGGCANONBRLBRK.DFF"));
    /* The barrel's effect also starts at the base's height. */
    barrelEffect.field_0x40 = m_baseInfo->m_position.y;
    barrelEffect.field_0x34 = 1.0f;
    barrelEffect.field_0x4A = 0;
    barrelEffect.field_0x54 = 1;
    fn_8015D93C(&barrelEffect);
}

void UnkSoundHandle_801D3DC8::fn_800CCE14(const Fn8040Vector3 *position) {
    field_0xC = *position;
}

void fn_800CCE38(Target *object, const Fn8040Vector3 &position) {
    object->m_position = position;
}

void EggCannon::fn_800CE858() {
    if (m_barrelModel) {
        Fn8040Matrix34 pitch(lbl_805E0720);
        fn_8040B884(&pitch, m_pitch);
        m_barrelMatrix = fn_8001E044(m_barrelMatrix, pitch);
        fn_80049690(&m_barrelInfo->m_position, &m_barrelMatrix);
        fn_800493C4(&m_barrelInfo->m_rotation, &m_barrelMatrix);
        m_barrelModel->fn_801633DC(&m_barrelMatrix);
    }
    if (m_target) {
        fn_800CCE38(m_target.get(), m_barrelInfo->m_position);
    }
}

void EggCannon::fn_800CE9E8() {
    if (m_barrelModel) {
        fn_80169EF0(&m_barrelMatrix, m_baseModel, 2, 0xFDF60);
    }
}

void EggCannon::fn_800CEA8C() {
    if (m_baseModel) {
        Fn8040Matrix34 yaw(lbl_805E0720);
        fn_8040B848(&yaw, m_yaw);
        m_baseMatrix = fn_8001E044(m_baseMatrix, yaw);
        fn_80049690(&m_baseInfo->m_position, &m_baseMatrix);
        fn_800493C4(&m_baseInfo->m_rotation, &m_baseMatrix);
        m_baseModel->fn_801633DC(&m_baseMatrix);
    }
}

void EggCannon::fn_800CEBE8() {
    if (m_baseModel) {
        int frame = m_fleet->field_0x0->m_baseFrames[m_index];
        fn_80169EF0(&m_baseMatrix, m_fleet->field_0x14, m_fleet->field_0x4->m_params.kind, frame);
    }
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

void EggFleet::fn_800CC4C4() {
    if (field_0x4->m_params.kind == 0) {
        field_0x1C.reset();
        field_0x14->fn_80162804();
        field_0x14->fn_80162A68(5, 0);
        field_0x14->fn_80160C28(0);
        field_0x14->fn_80160B18(0);
        fn_800CCCF8();
        field_0x38.Set(2);
        field_0x14->fn_80161230(field_0x4->m_params.kind, -1);
    } else {
        field_0x14->fn_80162790();
        field_0x14->fn_80161230(field_0x4->m_params.kind, -1);
        field_0x1C.reset();
        field_0x1C = fn_80166AF4();

        {
            UnkWeakHolder_800CC6C8 weakTarget;
            weakTarget.ptr = field_0x1C;
            field_0x14->fn_8015FA78(fn_80169D00, &weakTarget);
        }
        field_0x1C->fn_80167448(9);
    }
    field_0x24.reset();
}

EggFleetData::EggFleetData() {}

void EggFleet::fn_800CCA64(float damage, const boost::shared_ptr<CharInfo> &attacker) {
    if (!field_0x38.Test(1) && field_0x34 != 2) {
        EggFleetData *data = dynamic_cast<EggFleetData *>(field_0x8->m_adapterState);
        data->m_health -= damage;
        if (data->m_health < 0.0001f) {
            field_0x38.Set(1);
            field_0x38.Reset(3);
            if (attacker) {
                fn_8020642C(attacker, field_0x0->m_score);
            }
        } else {
            field_0x38.Set(3);
            field_0x44 = 0.5f;
        }
    }
}

void EggFleet::fn_800CCB48(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
    param.field_0x54 = 1;
    fn_800CCA64(param.field_0x50, fn_8015D570(&param));
    if (field_0x38.Test(1)) {
        param.field_0x54 = 3;
    }
}

void EggFleet::fn_800CC814() {
    field_0x60.fn_801D455C();

    Fn8040Vector3 position = field_0xC->m_position;
    position.z -= field_0x0->field_0x4;
    fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), field_0x0->m_destroySoundId,
                &position, 0, 1);

    for (std::vector<boost::shared_ptr<EggCannon> >::iterator it = field_0x48.begin();
         it != field_0x48.end(); ++it) {
        (*it)->fn_800CE6BC();
    }
    field_0x48.clear();

    fn_8000D664(UnkManager_80009548::Instance(), 0, 2.0f, 1.0f, 20.0f);
    fn_8034DE74(7, -2, 2.0f);
    fn_800C9B04(field_0x8);

    {
        boost::shared_ptr<Mission::Mission> mission =
            fn_800740E4(UnkManager_8006D6A8::Instance(), MISSION_DARK).lock();
        if (mission.get() != 0) {
            mission->fn_8016B224(1, 0);
        }
    }
    field_0x2C.reset();
    field_0x34 = 2;
}

bool EggFleet::fn_800CCBBC() {
    boost::shared_ptr<CharInfo> player =
        fn_800A8A7C(UnkManager_80074194::Instance(), &field_0xC->m_position).lock();
    if (!player) {
        return false;
    }

    Fn8040Vector3 center = field_0xC->m_position;
    Fn8040Vector3 playerPosition = player->m_position;
    center.y = 0.0f;
    playerPosition.y = 0.0f;
    Fn8040Vector3 distance = playerPosition - center;
    if (fn_8040CF50(distance) > field_0x4->m_params.rangeR) {
        return false;
    }
    if (player->m_position.y - field_0xC->m_position.y > field_0x4->m_params.rangeHeight) {
        return false;
    }
    return true;
}

void EggFleet::fn_800CCCF8() {
    Fn8040Vector3 position = field_0xC->m_position;
    position.z -= field_0x0->field_0x4;

    Fn8040Matrix34 matrix(lbl_805E0720);
    fn_8040B59C(&matrix, field_0xC->m_position);
    fn_8040B80C(&matrix, field_0xC->m_rotation.z);
    fn_8040B884(&matrix, field_0xC->m_rotation.x);
    fn_8040B848(&matrix, field_0xC->m_rotation.y);
    if (field_0x14) {
        field_0x14->fn_801633DC(&matrix);
    }
    if (field_0x24) {
        fn_800CCE38(field_0x24.get(), position);
    }
    if (field_0x2C) {
        Fn8040Vector3 offset = fn_8040B618(matrix, *field_0x0->field_0x28);
        const Fn8040Vector3 &targetPosition = offset + field_0xC->m_position;
        fn_802B44C8(field_0x2C.get(), &targetPosition);
    }
    if (field_0x60.field_0x0) {
        field_0x60.fn_800CCE14(&position);
    }
}

void EggFleet::fn_800CCE5C(UnkGadgetOwner_800C9CD0 *owner) {
    fn_800C9F14(owner, &field_0xC->m_position);
    fn_800C9ED4(owner, &field_0xC->m_rotation);
    field_0x34 = 0;
    field_0x3C = 0.0f;
}

void EggFleet::fn_800CCEB4() {
    fn_800CCE5C(field_0x8);
    fn_800CCCF8();
    field_0x14->fn_80162EF4();
    field_0x14->fn_8016108C();
    fn_800CC130();
    for (std::vector<boost::shared_ptr<EggCannon> >::iterator it = field_0x48.begin();
         it != field_0x48.end(); ++it) {
        (*it)->fn_800CEC68();
    }
}

/* Not matching (98.9%): the original calls the vector's operator[] and the smart pointer's
 * operator-> out of line when it picks the cannon to fire (USA (GUPE8P) 0x800CD240 and 0x800CD244),
 * and holds the travelled distance and MOVE_LENGTH in the other two float registers at the length
 * check (0x800CD16C). */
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
            field_0x60 = fn_801D3EF0(field_0x0->m_soundId, this);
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
            field_0x1C = fn_80166AF4();

            UnkWeakHolder_800CC6C8 weakTarget;
            weakTarget.ptr = field_0x1C;
            field_0x14->fn_8015FA78(fn_80169D00, &weakTarget);
            field_0x1C->fn_80167448(-1);
            field_0x1C->fn_80167010(-1);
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
            Fn8040Vector3 direction(0.0f, 0.0f, 1.0f);
            float step = dt * field_0x4->m_params.moveSpeed;
            field_0x3C += step;
            if (field_0x3C > field_0x4->m_params.moveLength) {
                step -= field_0x3C - field_0x4->m_params.moveLength;
                field_0x3C = field_0x4->m_params.moveLength;
            }
            direction = fn_8040D044(direction, field_0xC->m_rotation.z);
            direction = fn_8040D118(direction, field_0xC->m_rotation.x);
            direction = fn_8040D0AC(direction, field_0xC->m_rotation.y);
            direction *= step;
            field_0xC->m_position += direction;
        }
        if (!field_0x48.empty()) {
            field_0x40 -= dt;
            if (field_0x40 < 0.0f) {
                field_0x48[fn_8040EA90(field_0x48.size())]->field_0x8.Set(0);
                field_0x40 = field_0x4->m_params.fireTiming;
            }
        }
        break;
    case 2:
        if (field_0x4->m_params.kind == 0) {
            boost::shared_ptr<_stMtnPlayWork> work = field_0x14->fn_801602B4(0).lock();
            if (work && stMtnControlWorkFlag(work.get(), 0, 3, 1)) {
                field_0x4->m_flags |= 1;
            }
        }
        break;
    }

    fn_800CCCF8();
    field_0x14->fn_80162FB0(dt);
    if (field_0x1C) {
        field_0x1C->fn_8016761C(dt);
    }
    if (field_0x38.Test(3)) {
        field_0x44 -= dt;
        if (field_0x44 < 0.0f) {
            field_0x14->fn_8016271C();
            field_0x38.Set(4);
            field_0x38.Reset(3);
        } else if (lbl_8057D6A0.field_0x88.field_0x8 & 2) {
            field_0x14->fn_80162790();
        } else {
            field_0x14->fn_8016271C();
        }
    } else {
        field_0x38.Reset(4);
    }
    for (std::vector<boost::shared_ptr<EggCannon> >::iterator it = field_0x48.begin();
         it != field_0x48.end(); ++it) {
        (*it)->fn_800CECCC(dt);
    }
}

EggFleet::~EggFleet() {
    field_0x60.fn_801D455C();
}

void EggFleet::fn_800CC330(u32 index) {
    field_0x54.push_back(index);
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
