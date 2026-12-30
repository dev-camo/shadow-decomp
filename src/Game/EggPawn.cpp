/* EggPawn, the EGG_PAWN enemy, and its base EggPawnBase (class names from RTTI); original filename
 * unknown. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
/* The unit's .rodata starts with the zero templates of ToRwV3d.h and of EffectLauncher.h, which
 * includes it (0x28 bytes at USA (GUPE8P) 0x804C60A0), and the type names that
 * CharaColliBaseCharInfo.h and TNumEdit.h produce, in that order (0x804C60C8-0x804C616C); its
 * .data starts with their RTTI base lists (0x8052BF00-0x8052BF30) and its .sdata with the RTTI
 * records of CharaColliBase and TNumEdit. Matching workaround: nothing in this file uses the three
 * headers; their stand-in inline functions (see TNumEdit.h) emit that data. Revisit when the
 * original inline functions or their real callers are recovered. */
#include "Game/EffectLauncher.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/GadgetParamCursor.h"
#include "Game/TNumEdit.h"
#include "Game/EggPawn.h"
#include "Game/EnemyRender.h"
#include "Game/CharaColliAttack.h"
#include "Game/EnemyShield.h"
#include "Game/EnemyWeapon.h"
#include "Game/Gadget.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/ResourceOneFile.h"
#include "Game/SharedConstants.h"
#include "Game/VibrationRequest.h"
#include "Game/ResourceManager.h"
#include "Game/SoundId.h"
#include "Game/EnemyManager.h"
#include "Game/EnemyModel.h"
#include "Game/EnemyMotion.h"
#include "Game/EnemyMotionId.h"
#include "Game/Geometry.h"
#include "Game/TaskManager.h"
#include <cmath>
#include <cstdio>
#include <cstring>

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* The motion sequences of the enemy, in the order of its MOTION_ constants (names inferred). */
const MotionSequenceEntry s_moveMotions[1] = {
    {PAWN_RUN, -1, -1, 30, MOTION_LOOP},
};
const MotionSequenceEntry s_moveGunMotions[1] = {
    {PAWN_RUNG, -1, -1, 30, MOTION_LOOP},
};
const MotionSequenceEntry s_moveShieldMotions[1] = {
    {PAWN_RUNS, -1, -1, 30, MOTION_LOOP},
};
const MotionSequenceEntry s_moveGunShieldMotions[1] = {
    {PAWN_RUNGS, -1, -1, 30, MOTION_LOOP},
};
const MotionSequenceEntry s_dashMotions[1] = {
    {PAWN_SLIDING, -1, -1, 10, MOTION_LOOP},
};
const MotionSequenceEntry s_fallMotions[2] = {
    {PAWN_DROPGS, -1, -1, 30, MOTION_LOOP_IN_AIR},
    {PAWN_TOUCHGS, -1, -1, 10, MOTION_ONCE},
};
const MotionSequenceEntry s_waitMotions[1] = {
    {PAWN_WAIT, -1, -1, 30, MOTION_LOOP},
};
const MotionSequenceEntry s_waitGunMotions[1] = {
    {PAWN_WAITG, -1, -1, 30, MOTION_LOOP},
};
const MotionSequenceEntry s_waitShieldMotions[1] = {
    {PAWN_WAITS, -1, -1, 30, MOTION_LOOP},
};
const MotionSequenceEntry s_waitGunShieldMotions[1] = {
    {PAWN_WAITGS, -1, -1, 30, MOTION_LOOP},
};
const MotionSequenceEntry s_gunAttackMotions[2] = {
    {PAWN_GUN, 60, 60, 10, MOTION_ONCE},
    {PAWN_GUN, -1, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_gunAttackShieldMotions[2] = {
    {PAWN_GUNS, 60, 60, 10, MOTION_ONCE},
    {PAWN_GUNS, -1, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_yariAttackMotions[1] = {
    {PAWN_YARI, -1, -1, 10, MOTION_LOOP},
};
const MotionSequenceEntry s_yariAttackShieldMotions[1] = {
    {PAWN_YARIS, -1, -1, 10, MOTION_LOOP},
};
const MotionSequenceEntry s_tukiAttackMotions[1] = {
    {PAWN_TUKI, -1, -1, 10, MOTION_ONCE},
};
const MotionSequenceEntry s_guardMotions[2] = {
    {PAWN_GUARD, -1, -1, 10, MOTION_ONCE},
    {PAWN_GUARD, -1, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_unusedWaitMotions[1] = {
    {PAWN_WAIT, -1, -1, 30, MOTION_LOOP},
};
const MotionSequenceEntry s_damageFrontMotions[4] = {
    {PAWN_DAMAGE1, -1, 14, 0, MOTION_ONCE},
    {PAWN_DAMAGE1, 14, 15, 0, MOTION_LOOP_IN_AIR},
    {PAWN_DAMAGE1, 15, -1, 0, MOTION_ONCE},
    {PAWN_REVIVAL1, -1, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_damageBackMotions[4] = {
    {PAWN_DAMAGE2, -1, 14, 0, MOTION_ONCE},
    {PAWN_DAMAGE2, 14, 15, 0, MOTION_LOOP_IN_AIR},
    {PAWN_DAMAGE2, 15, -1, 0, MOTION_ONCE},
    {PAWN_REVIVAL2, -1, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_deadFrontMotions[3] = {
    {PAWN_DAMAGE1, -1, 14, 0, MOTION_ONCE},
    {PAWN_DAMAGE1, 14, 15, 0, MOTION_LOOP_IN_AIR},
    {PAWN_DAMAGE1, 15, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_deadBackMotions[3] = {
    {PAWN_DAMAGE2, -1, 14, 0, MOTION_ONCE},
    {PAWN_DAMAGE2, 14, 15, 0, MOTION_LOOP_IN_AIR},
    {PAWN_DAMAGE2, 15, -1, 0, MOTION_ONCE},
};
const MotionSequence s_motionSequences[21] = {
    {s_moveMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_moveGunMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_moveShieldMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_moveGunShieldMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_dashMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_fallMotions, 2, NEXT_SEQUENCE_DEFAULT},
    {s_waitMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_waitGunMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_waitShieldMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_waitGunShieldMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_gunAttackMotions, 2, NEXT_SEQUENCE_DEFAULT},
    {s_gunAttackShieldMotions, 2, NEXT_SEQUENCE_DEFAULT},
    {s_yariAttackMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_yariAttackShieldMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_tukiAttackMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_guardMotions, 2, NEXT_SEQUENCE_DEFAULT},
    {s_unusedWaitMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_damageFrontMotions, 4, NEXT_SEQUENCE_DEFAULT},
    {s_damageBackMotions, 4, NEXT_SEQUENCE_DEFAULT},
    {s_deadFrontMotions, 3, NEXT_SEQUENCE_DEFAULT},
    {s_deadBackMotions, 3, NEXT_SEQUENCE_DEFAULT},
};
const MotionSequenceTable s_motionTable = {s_motionSequences, 21};

/* The model part of the enemy (CreateRender) and of its shield (CreateShield). */
const EnemyModelPartDesc s_pawnParts[1] = {
    {4, -1},
};
const EnemyModelPartDesc s_pawnShieldParts[1] = {
    {3, -1},
};

/* The weapon kind passed to EnemyWeapon's constructor for each weapon type. */
const Weapon::Kind::Id s_weaponKinds[4] = {Weapon::Kind::None, Weapon::Kind::EggGun,
                                           Weapon::Kind::EggBazooka, Weapon::Kind::EggSpear};

const char *EggPawn::s_name = "EggPawn";

EggPawnBase::EggPawnBase() : EnemyWalker(ENEMY_EGG_PAWN), m_weapon(0) {
    SetEnemy(this);
    SetMotionTable(&s_motionTable);
    m_hasShield = false;
    m_appearDelay = 0.0f;
    m_appearEffectPlayed = false;
    m_dashEffectRequested = false;
}

EggPawnBase::~EggPawnBase() {
    if (!m_shield.expired()) {
        m_shield.lock()->Release();
        m_shield.reset();
    }
    if (m_weapon != 0) {
        delete m_weapon;
        m_weapon = 0;
    }
}

ScoreId EggPawnBase::GetScoreId() {
    if (IsEggSpecificStage()) {
        return m_setData.haveShield != 0 ? SCORE_EGG_PAWN_SHIELD_SPECIFIC : SCORE_EGG_PAWN_SPECIFIC;
    }
    return m_setData.haveShield != 0 ? SCORE_EGG_PAWN_SHIELD : SCORE_EGG_PAWN;
}

void EggPawnBase::LoadSetData(SetAdapter *owner) {
    TEnemySetBase::LoadSetData(owner);
    owner->GetParams(&m_setData, sizeof(m_setData));
    if (m_setData.appearType != APPEAR_WAIT_ACT) {
        GetPosition().x += m_setData.offsetPosX;
        GetPosition().y += m_setData.offsetPosY;
        GetPosition().z += m_setData.offsetPosZ;
    }
    if (m_setData.haveShield != 0) {
        m_hasShield = true;
    }
    if (m_setData.appearType == APPEAR_WARP) {
        m_appearDelay = 1.0f;
    }
}

void EggPawnBase::CreateRender() {
    ResourceManager *resources = ResourceManager::Instance();
    int key = m_resourceKey;
    unsigned int boneId = resources->GetBoneId(key, 5);
    u32 motionId = resources->GetMotionId(key, 7);
    m_render = EnemyRender::Create(key, EnemyModelDesc(s_pawnParts, 1), boneId, motionId);
}

boost::weak_ptr<EnemyShield> EggPawnBase::CreateShield() {
    boost::weak_ptr<EnemyShield> shield =
        EnemyShield::Create(this, EnemyModelDesc(s_pawnShieldParts, 1), 0xD4A);
    return shield;
}

void EggPawnBase::OnDeath() {
    EnemyStatusCommon::OnDeath();
    if (!m_shield.expired()) {
        m_shield.lock()->Detach();
        m_shield.reset();
    }
    if (m_weapon != 0) {
        float yaw = GetRotation().y;
        if (m_enemy->m_status->GetDamageDirection() == DAMAGE_BACK) {
            yaw = -yaw;
        }
        Vector3 velocity = RotateY(Vector3(0.0f, 20.0f, 10.0f), yaw);
        m_weapon->Drop(velocity);
        delete m_weapon;
        m_weapon = 0;
        m_setData.weaponType = WEAPON_NONE;
    }
}

void EggPawnBase::SetupDisplay() {
    EnemyDispCommon::SetupDisplay();
    if (m_shield.expired() && m_hasShield) {
        m_shield = CreateShield();
    }
    if (m_weapon == 0 && GetWeaponType() != WEAPON_NONE) {
        m_weapon = new EnemyWeapon(boost::weak_ptr<CharInfo>(GetCharInfo()),
                                   s_weaponKinds[GetWeaponType()]);
    }
    m_control->ResetCtrl();
}

void EggPawnBase::UpdateDisplay(float dt) {
    EnemyWalkerCommon::UpdateDisplay(dt);
    if (m_weapon != 0) {
        m_weapon->SetInvertedMountPose(m_enemy->m_display->GetMotion()->GetNodeMatrix(0xD49));
        m_weapon->SetAlpha(GetAlpha());
        m_weapon->Update(dt);
    }
    if (m_dashEffectRequested) {
        if (!IsGroundEffectActive()) {
            PlaySound(SE_EN026_EPDASH);
        }
        PlayDashEffect();
    }
    m_dashEffectRequested = false;
}

bool EggPawnBase::OnDisplayEvent(EnemyDisplayEvent *event) {
    if (EnemyDispCommon::OnDisplayEvent(event)) {
        return true;
    }
    switch (event->id) {
    case EnemyDisplayEvent::EGG_LANDING:
        Vibration::StartWithPos(10, &GetPosition(), Vibration::PAD_ALL);
        PlaySound(SE_EN023_EPLANDING);
        return true;
    case EnemyDisplayEvent::EGG_FOOTSTEP:
        PlayLimitedSound(SE_EN024_EPFOOTSTEP);
        PlayFootstepEffect();
        return true;
    case EnemyDisplayEvent::EGG_PAWN_DASH:
        m_dashEffectRequested = true;
        break;
    case EnemyDisplayEvent::EGG_PAWN_SPEAR:
        PlaySound(SE_EN027_EPSPEAR);
        break;
    }
    return false;
}

void EggPawnBase::OnMotionEvent(EnemyMotionEventArg &event) {
    EnemyDispCommon::OnMotionEvent(event);
    EnemyWeapon *weapon = m_weapon;
    if (weapon != 0 && event.eventId == EnemyMotionEventArg::MOTION_ATTRIBUTE &&
        static_cast<const EnemyMotionAttribute *>(event.payload)->kind ==
            EnemyMotionAttribute::ATTACK) {
        weapon->m_aimAtPlayer = false;
        weapon->Shoot();
    }
}

EggPawnBase::AppearType EggPawnBase::GetAppearType() {
    return static_cast<AppearType>(m_setData.appearType);
}

EggPawnBase::WeaponType EggPawnBase::GetWeaponType() {
    return static_cast<WeaponType>(m_setData.weaponType);
}

bool EggPawnBase::HasShield() const {
    return m_hasShield;
}

int EggPawnBase::GetWaitMotion() const {
    if (m_setData.weaponType == WEAPON_AUTORIFLE || m_setData.weaponType == WEAPON_BAZOOKA) {
        if (m_hasShield) {
            return MOTION_WAIT_GUN_SHIELD;
        }
        return MOTION_WAIT_GUN;
    }
    return m_hasShield ? MOTION_WAIT_SHIELD : MOTION_WAIT;
}

int EggPawnBase::GetMoveMotion() {
    if (m_setData.weaponType == WEAPON_AUTORIFLE || m_setData.weaponType == WEAPON_BAZOOKA) {
        if (m_hasShield) {
            return MOTION_MOVE_GUN_SHIELD;
        }
        return MOTION_MOVE_GUN;
    }
    return m_hasShield ? MOTION_MOVE_SHIELD : MOTION_MOVE;
}

int EggPawnBase::GetFallMotion() {
    return MOTION_FALL;
}

int EggPawnBase::GetCautionMotion() const {
    return GetWaitMotion();
}

int EggPawnBase::GetAttackMotion() {
    if (m_setData.weaponType == WEAPON_AUTORIFLE || m_setData.weaponType == WEAPON_BAZOOKA) {
        if (m_hasShield) {
            return MOTION_GUN_ATTACK_SHIELD;
        }
        return MOTION_GUN_ATTACK;
    }
    if (m_setData.weaponType == WEAPON_LANCE) {
        return m_hasShield ? MOTION_YARI_ATTACK_SHIELD : MOTION_YARI_ATTACK;
    }
    return MOTION_WAIT;
}

int EggPawnBase::GetDamageMotion() const {
    return m_status->GetDamageDirection() == DAMAGE_FRONT ? MOTION_DAMAGE_FRONT
                                                          : MOTION_DAMAGE_BACK;
}

int EggPawnBase::GetDeadMotion() const {
    return m_status->GetDamageDirection() == DAMAGE_FRONT ? MOTION_DEAD_FRONT : MOTION_DEAD_BACK;
}

int EggPawnBase::GetGuardMotion() {
    return MOTION_GUARD;
}

int EggPawnBase::GetDashMotion() const {
    return MOTION_DASH;
}

float EggPawnBase::GetMoveSpeed() const {
    if (GetCurrentMotion() == GetDashMotion()) {
        return 2.0f * EnemyParamCommon::GetMoveSpeed();
    }
    return EnemyParamCommon::GetMoveSpeed();
}

void EggPawnBase::ResetFromSetData(SetAdapter *owner) {
    LoadSetData(owner);
    SetDisplayPose(GetPosition(), GetRotation());
    m_control->ResetCtrl();
}

float EggPawnBase::GetWaitActMoveSpeedRatio(WaitActPointIndex index) {
    return WaitActParam<EggPawnSetData>::GetMoveSpeedRatio(m_setData, index);
}

int EggPawnBase::GetWaitActType(WaitActPointIndex index) {
    return WaitActParam<EggPawnSetData>::GetActionType(m_setData, index);
}

float EggPawnBase::GetWaitActTime(WaitActPointIndex index) {
    return WaitActParam<EggPawnSetData>::GetActionTime(m_setData, index);
}

Vector3 EggPawnBase::GetWaitActPosition(WaitActPointIndex index) const {
    Vector3 position;
    switch (index) {
    case WAIT_ACT_POS0:
        position = GetHomePosition();
        break;
    case WAIT_ACT_POS1:
        position = GetHomePosition();
        position.x += m_setData.pos1.x;
        position.z += m_setData.pos1.z;
        break;
    case WAIT_ACT_POS2:
        position = GetHomePosition();
        position.x += m_setData.pos2.x;
        position.z += m_setData.pos2.z;
        break;
    case WAIT_ACT_RANDOM_POS:
        GetRandomPositionNearHome(&position, GetRandomMoveRange());
        break;
    }
    return position;
}

float EggPawnBase::GetRandomMoveRange() const {
    return m_setData.pos1.actionTime;
}

int EggPawnBase::GetWaitActMotion(WaitActPointIndex index) {
    switch (GetWaitActType(index)) {
    case 0:
        return GetWaitMotion();
    case 1:
        return GetAttackMotion();
    case 2:
        return GetWaitMotion();
    }
    return GetWaitMotion();
}

WaitActMoveType EggPawnBase::GetWaitActMoveType() {
    return static_cast<WaitActMoveType>(m_setData.waitActMoveType);
}

void EggPawnBase::CheckAppearance() {
    // The PS2 release (SLUS-21261, 0x48ECCC) also tests WARP separately.
    if (m_setData.appearType != APPEAR_WAIT_ACT || m_setData.appearType == APPEAR_WARP) {
        if (!m_enemy->IsInBoundary(m_control->GetTargetPosition())) {
            if (m_weapon != 0) {
                m_weapon->Hide();
            }
            m_enemy->m_status->SetAppeared(false);
            m_enemy->m_status->SetHidden(true);
            return;
        }
        if ((m_appearDelay -= GetDeltaTime()) >= 0.0f) {
            if (!m_appearEffectPlayed) {
                m_appearEffectPlayed = true;
                PlayAppearEffect();
            }
            if (m_weapon != 0) {
                m_weapon->Hide();
            }
            m_enemy->m_status->SetAppeared(false);
            m_enemy->m_status->SetHidden(true);
            return;
        }
    }
    if (m_weapon != 0) {
        m_weapon->Show();
    }
    m_status->SetHidden(false);
    m_status->SetAppeared(true);
}

void EggPawnBase::OnDamage(AttackCallbackParam *param) {
    boost::shared_ptr<CharaColliAttack> attack(param->m_attacker);
    if (!m_shield.expired() && attack) {
        if (attack->m_kindFlags & ATTACK_KIND_BULLET) {
            if (std::fabs(m_enemy->GetYawDifference(param->m_direction)) < 0.5f * g_pi) {
                param->m_result = ATTACK_RESULT_BLOCKED;
                GetStatusFlags()->Set(BIT_GUARD_REQUESTED);
                PlaySound(SE_EN116_GUNSHIELD1);
                return;
            }
        }
        if (!(attack->m_kindFlags & ATTACK_KIND_DASH)) {
            m_shield.lock()->AbsorbDamage(param);
            param->m_result = ATTACK_RESULT_DAMAGED;
            if (m_shield.lock()->IsDetached()) {
                PlaySound(SE_EN117_GUNSHIELD2);
                m_knockbackPending = true;
                m_shield.reset();
                m_hasShield = false;
            } else {
                PlaySound(SE_EN116_GUNSHIELD1);
                GetStatusFlags()->Set(BIT_GUARD_REQUESTED);
            }
        }
    }
    EnemyStatusCommon::OnDamage(param);
}

EggPawn::EggPawn(Task *parent, SetAdapter *owner)
    : EnemyTemplate<EggPawnBase, EggPawnAI>(parent, owner) {
    SetEnemy(this);
    m_name = s_name;
}

EggPawn::~EggPawn() {}

void EggPawn::Initialize() {
    ResourceManager *resources = ResourceManager::Instance();
    resources->Register(RESOURCE_EGG_PAWN, new ResourceOneFile("enemy/EggPawnData.one", false));
}

void EggPawn::Finalize() {
    ResourceManager::Instance()->Remove(RESOURCE_EGG_PAWN);
}

void EggPawn::Create(SetAdapter *owner) {
    new EggPawn(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy), owner);
}

static const char *s_appearTypeLabels[4] = {
    "AppearType : WAIT_ACT",
    "AppearType : OFFSET",
    "AppearType : WARP",
    "AppearType : DASH",
};

static const char *s_weaponLabels[4] = {
    "Weapon : NONE",
    "Weapon : AUTORIFLE",
    "Weapon : BAZOOKA",
    "Weapon : LANCE",
};

static const char *s_actionTypeLabels[3] = {
    "ActionType : NONE",
    "ActionType : ATTACK",
    "ActionType : HIDE",
};

/* The label that GetEggPawnParamLabel returns for the entries it does not name itself. */
static char s_label[0x80];

/* Label callback of the WeaponType to Pos2_MoveSpeedRatio entries (name inferred): labels for the
 * WeaponType and AppearType values (recording the appear type), the entry names of the OffsetPos
 * entries unless the appear type is WAIT_ACT, and otherwise WaitActParam's label for the entry. */
const char *GetEggPawnParamLabel(GadgetParamCursor *cursor) {
    static int s_appearType = EggPawnBase::APPEAR_WAIT_ACT;
    strcpy(s_label, WaitActParam<EggPawnSetData>::GetLabel(cursor, s_actionTypeLabels));
    switch (cursor->m_index) {
    case 9:
        s_appearType = cursor->m_value;
        return s_appearTypeLabels[cursor->m_value];
    case 8:
        return s_weaponLabels[cursor->m_value];
    case 10:
    case 11:
    case 12:
        if (s_appearType != EggPawnBase::APPEAR_WAIT_ACT) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    }
    return s_label;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "MoveRange", 0, 0, 0, 200.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchRange", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchAngle", 0, 0, 0, 0.0f, -360.0f, 360.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchWidth", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeight", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeightOffset", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINT32, "HaveShield", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINT32, "WeaponType", 0, 0, 3, 0.0f, 0.0f, 0.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINT32, "AppearType", 0, 0, 3, 0.0f, 0.0f, 0.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINGLE, "OffsetPos_X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINGLE, "OffsetPos_Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINGLE, "OffsetPos_Y", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINT32, "WaitActMoveType", 0, 0, 3, 0.0f, 0.0f, 0.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINGLE, "Pos0_ActionTime", 0, 0, 0, 3.0f, 0.0f, 65536.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINT32, "Pos0_ActionType", 0, 0, 2, 0.0f, 0.0f, 0.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINGLE, "Pos0_MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINGLE, "Pos1_X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINGLE, "Pos1_Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINGLE, "Pos1_ActionTime", 0, 0, 0, 3.0f, 0.0f, 65536.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINT32, "Pos1_ActionType", 0, 0, 2, 0.0f, 0.0f, 0.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINGLE, "Pos1_MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINGLE, "Pos2_X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINGLE, "Pos2_Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINGLE, "Pos2_ActionTime", 0, 0, 0, 3.0f, 0.0f, 65536.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINT32, "Pos2_ActionType", 0, 0, 2, 0.0f, 0.0f, 0.0f, GetEggPawnParamLabel, 0},
    {PARAM_SINGLE, "Pos2_MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetEggPawnParamLabel, 0},
    {PARAM_END},
};

/* Descriptor for the "EGG_PAWN" gadget type (name inferred). */
GadgetTypeInfo g_eggPawnGadgetTypeInfo = {
    "EGG_PAWN", EggPawn::Initialize, EggPawn::Finalize, EggPawn::Create, 0, 0, 0x79, 2, 0,
    5,          s_paramInfo,
};
