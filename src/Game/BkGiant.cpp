/* BkGiant, the BK_GIANT enemy: the enemy part and its gadget task (class names from RTTI);
 * original filename unknown. Functions are defined in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/BkGiant.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliAttack.h"
#include "Game/EffectElement.h"
#include "Game/EnemyCharInfo.h"
#include "Game/EnemyEffect.h"
#include "Game/EnemyWeapon.h"
#include "Game/Gadget.h"
#include "Game/GadgetParamCursor.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/ResourceOneFile.h"
#include "Game/SharedConstants.h"
#include "Game/EnemyRender.h"
#include "Game/Random.h"
#include "Game/UnkEnemyParaData_8017B8E4.h"
#include "Game/CameraManager.h"
#include "Game/ResourceManager.h"
#include "Game/SoundId.h"
#include "Game/fn_80169BB0.h"
#include "Game/fn_801A35AC.h"
#include "Game/fn_801A4430.h"
#include "Game/Geometry.h"
#include "Game/TaskManager.h"
#include <cmath>

using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

namespace BkGiant {

const char *GetBkGiantParamLabel(GadgetParamCursor *cursor);

/* Parameter groups passed to EnemyParamCommon's slot 0x40 (names inferred; layout from its
 * readers). */
const UnkEnemyParaEntry_800C9178 s_waitMotions[1] = {
    {7, -1, -1, 20, 1},
};
const UnkEnemyParaEntry_800C9178 s_moveMotions[1] = {
    {1, -1, -1, 10, 1},
};
const UnkEnemyParaEntry_800C9178 s_fallMotions[2] = {
    {5, -1, -1, 30, 2},
    {6, -1, -1, 10, 0},
};
const UnkEnemyParaEntry_800C9178 s_guardMotions[2] = {
    {10, -1, -1, 10, 0},
    {10, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 s_swordAttackMotions[1] = {
    {3, -1, -1, 20, 0},
};
const UnkEnemyParaEntry_800C9178 s_hammerAttackMotions[1] = {
    {2, -1, -1, 20, 0},
};
const UnkEnemyParaEntry_800C9178 s_barrelAttackMotions[2] = {
    {12, -1, -1, 20, 0},
    {11, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 s_rejectAttackMotions[1] = {
    {4, -1, -1, 10, 0},
};
const UnkEnemyParaEntry_800C9178 s_damageMotions[1] = {
    {8, -1, -1, 30, 0},
};
const UnkEnemyParaEntry_800C9178 s_deadMotions[1] = {
    {9, -1, -1, 30, 0},
};
const UnkEnemyParaGroup_800C961C s_motionGroups[10] = {
    {s_waitMotions, 1, -3},         {s_moveMotions, 1, -3},         {s_fallMotions, 2, -3},
    {s_guardMotions, 2, -3},        {s_swordAttackMotions, 1, -3},  {s_hammerAttackMotions, 1, -3},
    {s_barrelAttackMotions, 2, -3}, {s_rejectAttackMotions, 1, -3}, {s_damageMotions, 1, -3},
    {s_deadMotions, 1, -3},
};
const UnkEnemyParaData_8017B8E4 s_motionSequences = {s_motionGroups, 10};

/* The weapon kind of each weapon type (BLACK_SWORD, DARK_HAMMER, BIG_BARREL), passed to
 * EnemyWeapon's constructor. */
static const Weapon::Kind::Id s_weaponKinds[3] = {
    Weapon::Kind::BlackSword, Weapon::Kind::DarkHammer, Weapon::Kind::BigBarrel};

/* The display model's single part. */
static const Unk801A35ACEntry s_modelParts[1] = {
    {3, -1},
};

const char *BkGiantTask::s_name = "BkGiant";

static const char *s_weaponTypeLabels[3] = {
    "Weapon : BLACK_SWORD",
    "Weapon : DARK_HAMMER",
    "Weapon : BIG_BARREL",
};

static const char *s_appearTypeLabels[2] = {
    "AppearType : WAIT",
    "AppearType : DROP",
};

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "MoveRange", 0, 0, 0, 200.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchRange", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchAngle", 0, 0, 0, 0.0f, -360.0f, 360.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchWidth", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeight", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeightOffset", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINT32, "AppearType", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetBkGiantParamLabel, 0},
    {PARAM_SINT32, "WeaponType", 0, 0, 2, 0.0f, 0.0f, 0.0f, GetBkGiantParamLabel, 0},
    {PARAM_SINGLE, "OffsetPos_Y", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetBkGiantParamLabel, 0},
    // The original spells this entry's name "Gurad"; its label callback shows it for 1.
    {PARAM_SINT32, "Gurad : ON", 1, 0, 1, 0.0f, 0.0f, 0.0f, GetBkGiantParamLabel, 0},
    {PARAM_END},
};

/* Descriptor for the "BK_GIANT" gadget type (name inferred). */
GadgetTypeInfo g_bkGiantGadgetTypeInfo = {
    "BK_GIANT",
    BkGiantTask::Initialize,
    BkGiantTask::Finalize,
    BkGiantTask::Create,
    0,
    0,
    0x8C,
    2,
    0,
    5,
    s_paramInfo,
};

BkGiant::BkGiant()
    : EnemyWalkerCommon(ENEMY_BK_GIANT), m_weapon(NULL), m_voiceTimer(RandomRange(8.0f, 12.0f)) {
    SetEnemy(this);
    fn_8019B4BC(&s_motionSequences);
    m_hitCount = 0;
    m_hitTimer = 0.0f;
}

BkGiant::~BkGiant() {
    if (m_weapon != NULL) {
        delete m_weapon;
        m_weapon = NULL;
    }
}

void BkGiant::fn_8019B35C(SetAdapter *owner) {
    fn_8019B360(owner);
    fn_8019B404(GetPosition(), GetRotation());
    m_control->ResetCtrl();
}

void BkGiant::fn_8019B360(SetAdapter *owner) {
    TEnemySetBase::fn_8019B360(owner);
    owner->GetParams(&m_setData, sizeof(m_setData));
    if (m_setData.appearType == APPEAR_DROP) {
        GetPosition().y += m_setData.offsetY;
    }
}

void BkGiant::fn_801A7FA0() {
    if (m_setData.appearType == APPEAR_DROP && !IsInBoundary(m_control->GetTargetPosition())) {
        m_status->fn_8017B718(1);
        m_status->fn_8017B710(0);
        if (m_weapon != NULL) {
            m_weapon->fn_801AA830();
        }
    } else {
        if (m_weapon != NULL) {
            m_weapon->fn_801AA868();
        }
        m_status->fn_8017B718(0);
        m_status->fn_8017B710(1);
    }
}

void BkGiant::fn_801919C0() {
    ResourceManager *resources = ResourceManager::Instance();
    int key = m_resourceKey;
    unsigned int boneId = resources->GetBoneId(key, 4);
    unsigned int motionId = resources->GetMotionId(key, 6);
    EnemyDispCommon::field_0x14 =
        EnemyRender::Create(key, Unk801A35ACDescriptor(s_modelParts, 1), boneId, motionId);
}

void BkGiant::fn_8019B3A0() {
    EnemyDispCommon::fn_8019B3A0();
    if (m_weapon == NULL) {
        m_weapon = new EnemyWeapon(boost::weak_ptr<CharInfo>(GetCharInfo()),
                                   s_weaponKinds[GetWeaponType()]);
    }
}

void BkGiant::fn_801A84DC() {
    EnemyStatusCommon::fn_801A84DC();
    PlayVoice(SE_EN053_BIGVOICE4);
    if (m_weapon != NULL) {
        float yaw = GetRotation().y;
        if (m_enemy->m_status->GetDamageDirection() == DAMAGE_BACK) {
            yaw = -yaw;
        }
        Vector3 offset = RotateY(Vector3(0.0f, 20.0f, 10.0f), yaw);
        m_weapon->fn_801AA8A0(offset);
        delete m_weapon;
        m_weapon = NULL;
    }
}

void BkGiant::fn_8019B3A8(float dt) {
    EnemyWalkerCommon::fn_8019B3A8(dt);
    float sinceHit = m_hitTimer + dt;
    m_hitTimer = sinceHit;
    if (sinceHit > 10.0f) {
        m_hitCount = 0;
    }
    if (IsDamaged() && !WasDamaged()) {
        PlayVoice(SE_EN052_BIGVOICE3);
    }
    float timer = m_voiceTimer - dt;
    m_voiceTimer = timer;
    if (timer < 0.0f) {
        m_voiceTimer = RandomRange(8.0f, 12.0f);
        if (IsInBoundary(m_control->GetTargetPosition())) {
            PlaySound(SE_EN051_BIGVOICE2);
        } else {
            PlaySound(SE_EN050_BIGVOICE1);
        }
    }
    if (m_weapon != NULL) {
        Matrix34 *matrix = m_display->fn_8017CC74()->fn_801A46E4(0x1C);
        m_weapon->fn_801AB590(matrix);
        m_weapon->SetAlpha(GetAlpha());
        m_weapon->fn_801AB4F4(dt);
    }
}

void BkGiant::fn_8019B408(EnemyMotionEventArg &event) {
    EnemyDispCommon::fn_8019B408(event);
    EnemyWeapon *weapon = m_weapon;
    if (weapon != NULL && event.field_0x0 == 0x5000 &&
        static_cast<const int *>(event.field_0x4)[0] == 2) {
        weapon->field_0x0 = 0;
        weapon->fn_801AB3F0();
    }
}

bool BkGiant::fn_8019B40C(UnkEnemyDispEvent_8019B40C *event) {
    if (EnemyDispCommon::fn_8019B40C(event)) {
        return true;
    }
    switch (event->field_0x0) {
    case 0x15:
        CameraManager::Instance()->StartShake(0.5f, SonicteamUSA::System::Camera::CAMERA_SHAKE_WEAK,
                                              0);
        fn_8034DE08(8, &GetPosition(), -2);
        PlaySound(SE_EN044_BIGLANDING);
        break;
    case 0x16:
        PlaySound(SE_EN045_BIGFOOTSTEP);
        fn_8017CA2C();
        break;
    case 0x17:
        PlaySound(SE_EN048_BIGBLANDISH);
        break;
    case 0x18:
        PlaySound(SE_EN049_BIGDROP);
        break;
    }
    return true;
}

float BkGiant::fn_8019B4E8() const {
    return GetWeaponType() >= WEAPON_DARK_HAMMER ? 32.0f : 24.0f;
}

int BkGiant::fn_8017E14C() const {
    return fn_8018019C();
}

int BkGiant::fn_8017EE98() {
    return MOTION_MOVE;
}

int BkGiant::fn_8019B4C8() {
    return MOTION_FALL;
}

int BkGiant::fn_8018019C() const {
    return MOTION_WAIT;
}

int BkGiant::fn_8017FA78() {
    switch (GetWeaponType()) {
    case WEAPON_BLACK_SWORD:
        return MOTION_SWORD_ATTACK;
    case WEAPON_DARK_HAMMER:
        return MOTION_HAMMER_ATTACK;
    case WEAPON_BIG_BARREL:
        return MOTION_BARREL_ATTACK;
    }
    return fn_8017E14C();
}

int BkGiant::fn_8019B4D0() const {
    return MOTION_DAMAGE;
}

int BkGiant::fn_80180C58() const {
    return MOTION_DEAD;
}

int BkGiant::fn_8019B4D8() {
    return MOTION_GUARD;
}

/* With the guard set, a bullet that comes from within 135 degrees of the front turns the enemy
 * towards the attacker and is blocked. Otherwise a homing attack restarts the hit counter's timer
 * and counts. */
void BkGiant::fn_801A8020(AttackCallbackParam *param) {
    boost::shared_ptr<CharaColliAttack> attack(param->m_attacker);
    if (attack) {
        if (m_setData.guard != 0 && (attack->m_kindFlags & ATTACK_KIND_BULLET) &&
            std::fabs(m_enemy->GetYawDifference(param->m_direction)) < 0.75f * g_pi) {
            GetRotation().y = GetDirectionYaw(param->m_direction);
            fn_8017B83C()->Set(5);
            PlaySound(SE_EN047_BIGGUARD);
            param->m_result = ATTACK_RESULT_BLOCKED;
            return;
        }
        if (attack->m_kindFlags & ATTACK_KIND_HOMING_ATTACK) {
            m_hitTimer = 0.0f;
            m_hitCount++;
        }
    }
    EnemyStatusCommon::fn_801A8020(param);
}

ScoreId BkGiant::GetScoreId() {
    return GetWeaponType() >= WEAPON_DARK_HAMMER ? SCORE_BK_GIANT_HAMMER : SCORE_BK_GIANT;
}

void BkGiant::fn_801834D4() {
    Matrix34 *matrix = fn_8019448C(m_enemy->m_parameter->GetCenterNodeId());
    if (matrix != 0) {
        PlaySound(SE_EN010_HUGEBKEXPL);
        LaunchEnemyEffectAtMatrix(matrix, 0x23D);
    }
}

void BkGiant::fn_801812C8() {
    EnemyDispCommon::fn_801812C8();
    PlaySound(SE_EN046_BIGWARP);
}

BkGiantTask::BkGiantTask(Task *parent, SetAdapter *owner)
    : EnemyTemplate<BkGiant, BkGiantAI>(parent, owner) {
    SetEnemy(this);
    m_name = s_name;
}

BkGiantTask::~BkGiantTask() {}

/* Label callback of the AppearType, WeaponType, OffsetPos_Y and guard entries: the labels of the
 * two types (recording the appear type), the entry's own name for OffsetPos_Y with APPEAR_DROP,
 * and "Guard : OFF" or the entry's own name for the guard (name inferred). */
const char *GetBkGiantParamLabel(GadgetParamCursor *cursor) {
    static int s_appearType = 0;
    switch (cursor->m_index) {
    case 7:
        // m_value indexes the labels unchecked: it assumes the editor keeps the value in range.
        s_appearType = cursor->m_value;
        return s_appearTypeLabels[cursor->m_value];
    case 8:
        return s_weaponTypeLabels[cursor->m_value];
    case 9:
        if (s_appearType == BkGiant::APPEAR_DROP) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 10:
        if (cursor->m_value == 0) {
            return "Guard : OFF";
        }
        return cursor->m_params[cursor->m_index].name;
    }
    return "";
}

void BkGiantTask::Initialize() {
    ResourceManager *resources = ResourceManager::Instance();
    resources->Register(RESOURCE_BK_GIANT, new ResourceOneFile("enemy/BkGiantData.one", false));
}

void BkGiantTask::Finalize() {
    ResourceManager::Instance()->Remove(RESOURCE_BK_GIANT);
}

void BkGiantTask::Create(SetAdapter *owner) {
    new BkGiantTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy), owner);
}

bool BkGiant::fn_801A84AC() {
    return false;
}

} // namespace BkGiant
