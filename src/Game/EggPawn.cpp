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
#include "Game/Geometry.h"
#include "Game/TaskManager.h"
#include <cmath>
#include <cstdio>
#include <cstring>

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* Parameter groups passed to EnemyParamCommon's slot 0x40 (layout from its readers). */
const UnkEnemyParaEntry_800C9178 lbl_805F4ED8[1] = {
    {8, -1, -1, 30, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F4EE0[1] = {
    {9, -1, -1, 30, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F4EE8[1] = {
    {11, -1, -1, 30, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F4EF0[1] = {
    {10, -1, -1, 30, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F4EF8[1] = {
    {23, -1, -1, 10, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_804C616C[2] = {
    {3, -1, -1, 30, 2},
    {13, -1, -1, 10, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F4F00[1] = {
    {14, -1, -1, 30, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F4F08[1] = {
    {15, -1, -1, 30, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F4F10[1] = {
    {17, -1, -1, 30, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F4F18[1] = {
    {16, -1, -1, 30, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_804C617C[2] = {
    {4, 60, 60, 10, 0},
    {4, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804C618C[2] = {
    {5, 60, 60, 10, 0},
    {5, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F4F20[1] = {
    {18, -1, -1, 10, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F4F28[1] = {
    {19, -1, -1, 10, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F4F30[1] = {
    {24, -1, -1, 10, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804C619C[2] = {
    {21, -1, -1, 10, 0},
    {21, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F4F38[1] = {
    {14, -1, -1, 30, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_804C61AC[4] = {
    {1, -1, 14, 0, 0},
    {1, 14, 15, 0, 2},
    {1, 15, -1, 0, 0},
    {6, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804C61CC[4] = {
    {2, -1, 14, 0, 0},
    {2, 14, 15, 0, 2},
    {2, 15, -1, 0, 0},
    {7, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804C61EC[3] = {
    {1, -1, 14, 0, 0},
    {1, 14, 15, 0, 2},
    {1, 15, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804C6204[3] = {
    {2, -1, 14, 0, 0},
    {2, 14, 15, 0, 2},
    {2, 15, -1, 0, 0},
};
const UnkEnemyParaGroup_800C961C lbl_804C621C[21] = {
    {lbl_805F4ED8, 1, -3}, {lbl_805F4EE0, 1, -3}, {lbl_805F4EE8, 1, -3}, {lbl_805F4EF0, 1, -3},
    {lbl_805F4EF8, 1, -3}, {lbl_804C616C, 2, -3}, {lbl_805F4F00, 1, -3}, {lbl_805F4F08, 1, -3},
    {lbl_805F4F10, 1, -3}, {lbl_805F4F18, 1, -3}, {lbl_804C617C, 2, -3}, {lbl_804C618C, 2, -3},
    {lbl_805F4F20, 1, -3}, {lbl_805F4F28, 1, -3}, {lbl_805F4F30, 1, -3}, {lbl_804C619C, 2, -3},
    {lbl_805F4F38, 1, -3}, {lbl_804C61AC, 4, -3}, {lbl_804C61CC, 4, -3}, {lbl_804C61EC, 3, -3},
    {lbl_804C6204, 3, -3},
};
const UnkEnemyParaData_8017B8E4 lbl_805F4F40 = {lbl_804C621C, 21};

/* The model part of the enemy (CreateRender) and of its shield (CreateShield). */
const EnemyModelPartDesc s_pawnParts[1] = {
    {4, -1},
};
const EnemyModelPartDesc s_pawnShieldParts[1] = {
    {3, -1},
};

/* The weapon kind passed to EnemyWeapon's constructor for each weapon type. */
const Weapon::Kind::Id lbl_804C62C4[4] = {Weapon::Kind::None, Weapon::Kind::EggGun,
                                          Weapon::Kind::EggBazooka, Weapon::Kind::EggSpear};

const char *EggPawn::s_name = "EggPawn";

EggPawnBase::EggPawnBase() : EnemyWalker(ENEMY_EGG_PAWN), m_weapon(0) {
    SetEnemy(this);
    fn_8019B4BC(&lbl_805F4F40);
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
        m_setData.weaponType = 0;
    }
}

void EggPawnBase::SetupDisplay() {
    EnemyDispCommon::SetupDisplay();
    if (m_shield.expired() && m_hasShield) {
        m_shield = CreateShield();
    }
    if (m_weapon == 0 && fn_8017C8BC() != 0) {
        m_weapon =
            new EnemyWeapon(boost::weak_ptr<CharInfo>(GetCharInfo()), lbl_804C62C4[fn_8017C8BC()]);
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
        weapon->field_0x0 = 0;
        weapon->Shoot();
    }
}

EggPawnBase::AppearType EggPawnBase::GetAppearType() {
    return static_cast<AppearType>(m_setData.appearType);
}

int EggPawnBase::fn_8017C8BC() {
    return m_setData.weaponType;
}

bool EggPawnBase::HasShield() const {
    return m_hasShield;
}

int EggPawnBase::fn_8017E14C() const {
    if (m_setData.weaponType == 1 || m_setData.weaponType == 2) {
        if (m_hasShield) {
            return 9;
        }
        return 7;
    }
    return m_hasShield ? 8 : 6;
}

int EggPawnBase::fn_8017EE98() {
    if (m_setData.weaponType == 1 || m_setData.weaponType == 2) {
        if (m_hasShield) {
            return 3;
        }
        return 1;
    }
    return m_hasShield ? 2 : 0;
}

int EggPawnBase::fn_8019B4C8() {
    return 5;
}

int EggPawnBase::fn_8018019C() const {
    return fn_8017E14C();
}

int EggPawnBase::fn_8017FA78() {
    if (m_setData.weaponType == 1 || m_setData.weaponType == 2) {
        if (m_hasShield) {
            return 11;
        }
        return 10;
    }
    if (m_setData.weaponType == 3) {
        return m_hasShield ? 13 : 12;
    }
    return 6;
}

int EggPawnBase::fn_8019B4D0() const {
    return m_status->GetDamageDirection() == DAMAGE_FRONT ? 17 : 18;
}

int EggPawnBase::fn_80180C58() const {
    return m_status->GetDamageDirection() == DAMAGE_FRONT ? 19 : 20;
}

int EggPawnBase::fn_8019B4D8() {
    return 15;
}

int EggPawnBase::GetDashMotion() const {
    return 4;
}

float EggPawnBase::GetMoveSpeed() const {
    if (fn_8017B6F8() == GetDashMotion()) {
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
        return fn_8017E14C();
    case 1:
        return fn_8017FA78();
    case 2:
        return fn_8017E14C();
    }
    return fn_8017E14C();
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

extern "C" void fn_8017BA5C() {
    ResourceManager *resources = ResourceManager::Instance();
    resources->Register(RESOURCE_EGG_PAWN, new ResourceOneFile("enemy/EggPawnData.one", false));
}

extern "C" void fn_8017BA34() {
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

GadgetParamInfo lbl_8052BF5C[] = {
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

GadgetTypeInfo lbl_8052C3BC = {
    "EGG_PAWN", fn_8017BA5C, fn_8017BA34, EggPawn::Create, 0, 0, 0x79, 2, 0, 5, lbl_8052BF5C,
};
