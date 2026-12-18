/* FleetHolder (class name from RTTI); original filename unknown. */
#include "Game/FleetHolder.h"
#include "Game/EggFleet.h"
#include "Game/GadgetModelInfo.h"
#include "Game/Target.h"
#include "Game/UnkGadgetOwner_800C9CD0.h"
#include "Game/CharaColliAttack.h"
#include "Game/PlayerManage.h"
#include "Game/GiMissionTarget.h"
#include "Game/fn_80169BB0.h"
#include "Game/UnkTarget_80166AF4.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkEffectParams_8015F0B8.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/fn_8006_resource_list.h"
#include "Game/AngleConversion.h"
#include "Game/DebugDisp.h"
#include "Game/fn_8040_vector_types.h"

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
    FleetHolder *holder = new FleetHolder(fn_801EB304(fn_8001C4F8(), 11), owner);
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
    UnkSegment_80020A20 line(position, position + direction);
    fn_802E0AA0(line, lbl_805F06D8, 5.0f);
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
    baseEffect.field_0x44 = static_cast<RpClump *>(
        UnkResourceManager_800122D4::Instance()->GetData(1, "CN0402EGGCANONBASEBRK.DFF"));
    baseEffect.field_0x40 = m_baseInfo->m_position.y;
    baseEffect.field_0x34 = 1.0f;
    baseEffect.field_0x4A = 0;
    baseEffect.field_0x54 = 1;
    fn_8015D93C(&baseEffect);

    UnkEffectParams_8015F0B8 barrelEffect(m_barrelInfo, 0);
    barrelEffect.field_0x44 = static_cast<RpClump *>(
        UnkResourceManager_800122D4::Instance()->GetData(1, "CN0402EGGCANONBRLBRK.DFF"));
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
        if (m_target) {
            fn_800CCE38(m_target.get(), m_barrelInfo->m_position);
        }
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
        field_0x24.reset();
    }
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

bool EggFleet::fn_800CCBBC() {
    boost::shared_ptr<CharInfo> player = fn_800A8A7C(fn_80074194(), &field_0xC->m_position).lock();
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
