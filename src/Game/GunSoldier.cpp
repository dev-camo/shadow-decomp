/* GunSoldier::GunSoldierBase, the GUN_SOLDIER enemy, and its task GunSoldier::GunSoldier (class
 * names from RTTI); original filename unknown. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). TNumEdit.h comes first: the unit's .rodata starts
 * with its type names (USA (GUPE8P) 0x804CA768), followed by the zero templates of ToRwV3d.h and
 * the type names of CharaColliBaseCharInfo.h, which includes it through RangeBase.h. Matching
 * workaround: as in GunRobot.cpp and EggPawn.cpp, nothing else here uses the two headers; their
 * stand-in inline functions emit that data. Revisit with EggPawn's. */
#include "Game/GadgetParamCursor.h"
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/GunSoldier.h"
#include "Game/EnemyTarget.h"
#include "Game/EnemyCtrlFunc.h"
#include "Game/Gadget.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/UnkEnemyParaData_8017B8E4.h"
#include <cstdio>
#include "Game/SetAdapter.h"
#include "Game/CharaColliAttack.h"
#include "Game/SharedConstants.h"
#include "Game/EnemyManager.h"
#include "Game/VibrationRequest.h"
#include "Game/ResourceOneFile.h"
#include "Game/ResourceManager.h"
#include "Game/SoundId.h"
#include "Game/EnemyRender.h"
#include "Game/EnemyModel.h"
#include "Game/EnemyMotion.h"
#include "Game/Geometry.h"
#include "Game/TaskManager.h"
#include <cmath>

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

namespace GunSoldier {

static const int HINSHI_COLLISION_FLAGS = 0x200201;

// Outside the search boundary, the target must be within this range for messages 0 and 1.
static const float s_reactRangeSquared = MetersToUnits(30.0f) * MetersToUnits(30.0f);

/* GetGunSoldierDataIndex selects the suffix of the data file name. */
static const char *s_stageNames[9] = {
    "ark00", "ark50", "citii", "densi", "iseki", "jungl", "kichi", "nazca", "ark00",
};

/* The parameter groups that the constructor registers (fn_8019B4BC). */
const UnkEnemyParaEntry_800C9178 lbl_805F55A0[1] = {
    {1, -1, -1, 30, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F55A8[1] = {
    {2, -1, -1, 30, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_805F55B0[1] = {
    {3, -1, -1, 30, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_804CA828[2] = {
    {12, -1, -1, 30, 0},
    {12, -1, -1, 0, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_804CA838[2] = {
    {13, -1, -1, 30, 0},
    {13, -1, -1, 0, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_804CA848[2] = {
    {14, -1, -1, 30, 0},
    {14, -1, -1, 0, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_804CA858[2] = {
    {28, -1, -1, 30, 0},
    {28, -1, -1, 0, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_804CA868[4] = {
    {4, -1, 14, 0, 0},
    {4, 14, 15, 0, 2},
    {4, 15, -1, 0, 0},
    {31, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804CA888[4] = {
    {5, -1, 14, 0, 0},
    {5, 14, 15, 0, 2},
    {5, 15, -1, 0, 0},
    {32, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804CA8A8[2] = {
    {6, -1, -1, 30, 0},
    {6, -1, -1, 0, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_804CA8B8[2] = {
    {7, -1, -1, 30, 0},
    {7, -1, -1, 0, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_804CA8C8[3] = {
    {4, -1, 14, 0, 0},
    {4, 14, 15, 0, 2},
    {4, 15, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804CA8E0[3] = {
    {5, -1, 14, 0, 0},
    {5, 14, 15, 0, 2},
    {5, 15, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F55B8[1] = {
    {11, -1, -1, 20, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F55C0[1] = {
    {49, -1, -1, 10, 1},
};
const UnkEnemyParaEntry_800C9178 lbl_804CA8F8[2] = {
    {8, -1, -1, 30, 2},
    {10, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F55C8[1] = {
    {1, -1, -1, 30, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F55D0[1] = {
    {2, -1, -1, 30, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F55D8[1] = {
    {3, -1, -1, 30, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F55E0[1] = {
    {29, -1, -1, 30, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F55E8[1] = {
    {30, -1, -1, 30, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F55F0[1] = {
    {26, -1, -1, 30, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804CA908[4] = {
    {37, -1, -1, 10, 0},
    {37, 10, -1, 30, 0},
    {16, -1, -1, 0, 0},
    {1, -1, -1, 30, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804CA928[4] = {
    {38, -1, -1, 10, 0},
    {38, 10, -1, 30, 0},
    {17, -1, -1, 0, 0},
    {2, -1, -1, 30, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804CA948[4] = {
    {39, -1, -1, 10, 0},
    {39, 10, -1, 30, 0},
    {18, -1, -1, 0, 0},
    {3, -1, -1, 30, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804CA968[6] = {
    {40, -1, -1, 10, 0}, {40, 10, -1, 30, 0}, {19, -1, -1, 0, 0},
    {19, -1, -1, 0, 0},  {19, -1, -1, 0, 0},  {19, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804CA998[6] = {
    {41, -1, -1, 10, 0}, {41, 10, -1, 30, 0}, {20, -1, -1, 0, 0},
    {20, -1, -1, 0, 0},  {20, -1, -1, 0, 0},  {20, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804CA9C8[6] = {
    {42, -1, -1, 10, 0}, {42, 10, -1, 30, 0}, {21, -1, -1, 0, 0},
    {21, -1, -1, 0, 0},  {21, -1, -1, 0, 0},  {21, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804CA9F8[10] = {
    {43, -1, -1, 10, 0}, {43, 10, -1, 30, 0}, {22, -1, -1, 0, 0}, {22, -1, -1, 0, 0},
    {22, -1, -1, 0, 0},  {22, -1, -1, 0, 0},  {22, -1, -1, 0, 0}, {22, -1, -1, 0, 0},
    {22, -1, -1, 0, 0},  {22, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804CAA48[10] = {
    {44, -1, -1, 10, 0}, {44, 10, -1, 30, 0}, {23, -1, -1, 0, 0}, {23, -1, -1, 0, 0},
    {23, -1, -1, 0, 0},  {23, -1, -1, 0, 0},  {23, -1, -1, 0, 0}, {23, -1, -1, 0, 0},
    {23, -1, -1, 0, 0},  {23, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804CAA98[11] = {
    {46, -1, -1, 10, 0}, {46, 10, -1, 30, 0}, {24, -1, -1, 0, 0}, {24, -1, -1, 0, 0},
    {24, -1, -1, 0, 0},  {24, -1, -1, 0, 0},  {24, -1, -1, 0, 0}, {24, -1, -1, 0, 0},
    {24, -1, -1, 0, 0},  {24, -1, -1, 0, 0},  {24, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804CAAF0[4] = {
    {33, -1, -1, 10, 0},
    {33, 10, -1, 30, 0},
    {15, -1, -1, 0, 0},
    {1, -1, -1, 30, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804CAB10[4] = {
    {45, -1, -1, 10, 0},
    {45, 10, -1, 30, 0},
    {25, -1, -1, 0, 0},
    {1, -1, -1, 30, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_804CAB30[2] = {
    {47, -1, -1, 10, 0},
    {47, -1, -1, 0, 0},
};
const UnkEnemyParaEntry_800C9178 lbl_805F55F8[1] = {
    {9, -1, -1, 30, 0},
};
const UnkEnemyParaGroup_800C961C lbl_804CAB40[35] = {
    {lbl_805F55A0, 1, -3},  {lbl_805F55A8, 1, -3},  {lbl_805F55B0, 1, -3},  {lbl_804CA828, 2, -3},
    {lbl_804CA838, 2, -3},  {lbl_804CA848, 2, -3},  {lbl_804CA858, 2, -3},  {lbl_804CA868, 4, -3},
    {lbl_804CA888, 4, -3},  {lbl_804CA8A8, 2, -3},  {lbl_804CA8B8, 2, -3},  {lbl_804CA8C8, 3, -3},
    {lbl_804CA8E0, 3, -3},  {lbl_805F55B8, 1, -3},  {lbl_805F55C0, 1, -3},  {lbl_804CA8F8, 2, -3},
    {lbl_805F55C8, 1, -3},  {lbl_805F55D0, 1, -3},  {lbl_805F55D8, 1, -3},  {lbl_805F55E0, 1, -3},
    {lbl_805F55E8, 1, -3},  {lbl_805F55F0, 1, -3},  {lbl_804CA908, 4, -3},  {lbl_804CA928, 4, -3},
    {lbl_804CA948, 4, -3},  {lbl_804CA968, 6, -3},  {lbl_804CA998, 6, -3},  {lbl_804CA9C8, 6, -3},
    {lbl_804CA9F8, 10, -3}, {lbl_804CAA48, 10, -3}, {lbl_804CAA98, 11, -3}, {lbl_804CAAF0, 4, -3},
    {lbl_804CAB10, 4, -3},  {lbl_804CAB30, 2, -3},  {lbl_805F55F8, 1, -3},
};
const UnkEnemyParaData_8017B8E4 lbl_805F5600 = {lbl_804CAB40, 35};

/* The EnemyWeapon kind for each weapon type (0 has no weapon). */
static const Weapon::Kind::Id s_weaponKinds[7] = {
    Weapon::Kind::None,           Weapon::Kind::SurvivalKnife, Weapon::Kind::HandGun,
    Weapon::Kind::SubMachineGun,  Weapon::Kind::AutoRifle,     Weapon::Kind::Grenade,
    Weapon::Kind::AntiTankMissile};

GunSoldierBase::GunSoldierBase()
    : SoldierCommonBase(ENEMY_GUN_SOLDIER), m_weapon(0), m_targetInBoundary(false),
      m_waitVoiceRequested(false), m_recovered(false), field_0x357(false), field_0x358(false) {
    SetEnemy(this);
    fn_8019B4BC(&lbl_805F5600);
    field_0x344 = 0;
}

/* Release the shield model before deleting the weapon. */
GunSoldierBase::~GunSoldierBase() {
    if (!m_shield.expired()) {
        m_shield.lock()->Release();
        m_shield.reset();
    }
    if (m_weapon != 0) {
        delete m_weapon;
        m_weapon = 0;
    }
}

/* Rereads the placement, then puts the display at the position and rotation and resets the
 * control. */
void GunSoldierBase::ResetFromSetData(SetAdapter *owner) {
    LoadSetData(owner);
    SetDisplayPose(GetPosition(), GetRotation());
    m_control->ResetCtrl();
}

/* Limits value to [minimum, maximum] (helper name inferred). */
template <class T> inline void Clamp(T &value, T minimum, T maximum) {
    if (value < minimum) {
        value = minimum;
    }
    if (value > maximum) {
        value = maximum;
    }
}

/* A saved condition decides whether the soldier starts down, regardless of the
 * placement. If down, HaveShield selects the motion direction and the soldier
 * carries neither a shield nor a weapon. OFFSETPOS adds the position 1 offset. */
void GunSoldierBase::LoadSetData(SetAdapter *owner) {
    TEnemySetBase::LoadSetData(owner);
    owner->GetParams(&m_parameters, sizeof(m_parameters));
    Clamp(m_parameters.haveShield, 0, 1);
    Clamp(m_parameters.weaponType, 0, 6);
    Clamp<int>(m_parameters.appearType, APPEAR_STAND, APPEAR_HINSHI);
    Clamp(m_parameters.pos0WaitSec, 0.0f, 65536.0f);
    Clamp(m_parameters.pos0MoveSpeedRatio, 0.0f, 65536.0f);
    Clamp<int>(m_parameters.pos0WaitType, WAIT_RADIO_CONTACT, WAIT_KAMAE);
    Clamp(m_parameters.pos1X, -65536.0f, 65536.0f);
    Clamp(m_parameters.pos1Z, -65536.0f, 65536.0f);
    Clamp(m_parameters.pos1WaitSec, 0.0f, 65536.0f);
    Clamp(m_parameters.pos1MoveSpeedRatio, 0.0f, 65536.0f);
    Clamp<int>(m_parameters.pos1WaitType, WAIT_RADIO_CONTACT, WAIT_KAMAE);
    Clamp(m_parameters.pos2X, -65536.0f, 65536.0f);
    Clamp(m_parameters.pos2Z, -65536.0f, 65536.0f);
    Clamp(m_parameters.pos2WaitSec, 0.0f, 65536.0f);
    Clamp(m_parameters.pos2MoveSpeedRatio, 0.0f, 65536.0f);
    Clamp<int>(m_parameters.pos2WaitType, WAIT_RADIO_CONTACT, WAIT_KAMAE);
    SetupWaitPoints(m_parameters, GetHomePosition());

    if (owner->m_adapterState != 0) {
        STemporaryData *data = static_cast<STemporaryData *>(owner->m_adapterState);
        if (data != 0) {
            if (data->state == STemporaryData::NORMAL) {
                if (m_appearType == APPEAR_HINSHI) {
                    m_appearType = APPEAR_STAND;
                }
            } else if (data->state == STemporaryData::HINSHI) {
                if (m_appearType != APPEAR_HINSHI) {
                    m_appearType = APPEAR_HINSHI;
                }
            } else if (data->state == STemporaryData::RECOVERED) {
                if (m_appearType == APPEAR_HINSHI) {
                    m_appearType = APPEAR_STAND;
                }
                m_recovered = true;
            }
        }
    } else {
        STemporaryData *data = new STemporaryData();
        if (data != 0) {
            if (m_appearType == APPEAR_HINSHI) {
                data->state = STemporaryData::HINSHI;
            }
            owner->SetState(data);
        }
    }
    if (m_appearType == APPEAR_HINSHI) {
        field_0x357 = m_hasShield ? 1 : 0;
        m_hasShield = false;
        m_weaponType = 0;
        m_parameters.weaponType = 0;
    }
    if (m_appearType == APPEAR_OFFSET) {
        GetPosition().x += m_parameters.pos1X;
        GetPosition().y += m_parameters.pos1WaitSec;
        GetPosition().z += m_parameters.pos1Z;
    }
}

/* Outside the boundary in appear type OFFSETPOS (4) the weapon is put away and the enemy turns
 * inactive; otherwise the weapon is readied and the enemy turns active (as in BkGiant). */
void GunSoldierBase::CheckAppearance() {
    if (m_appearType == APPEAR_OFFSET && !IsInBoundary(m_control->GetTargetPosition())) {
        if (m_weapon != 0) {
            m_weapon->Hide();
        }
        m_status->SetHidden(true);
        m_status->SetAppeared(false);
    } else {
        if (m_weapon != 0) {
            m_weapon->Show();
        }
        m_status->SetHidden(false);
        m_status->SetAppeared(true);
    }
}

/* Builds the display model from parts 4 and 3 (3 under frame 30) of this enemy's pack. */
void GunSoldierBase::CreateRender() {
    EnemyModelPartDesc parts[2] = {{4, -1}, {3, 30}};
    ResourceManager *resources = ResourceManager::Instance();
    int key = m_resourceKey;
    unsigned int boneId = resources->GetBoneId(key, 7);
    u32 motionId = resources->GetMotionId(key, 8);
    m_render = EnemyRender::Create(key, EnemyModelDesc(parts, 2), boneId, motionId);
}

void GunSoldierBase::SetupStatus() {
    EnemyStatusCommon::SetupStatus();
    if (m_appearType == APPEAR_HINSHI) {
        m_hp = 0.0f;
        m_deadFlag.Reset(true);
        /* In USA (GUPE8P) the base call above creates the targets. Japan (GUPJ8P)
         * and PAL (GUPP8P) defer both creation and disabling to OnAppear. */
#if defined(VERSION_GUPE8P)
        m_targets->Disable();
#endif
        SetMissionTargetVisible(false);
    }
}

void GunSoldierBase::BeginStatusUpdate(float dt) {
    EnemyStatusCommon::BeginStatusUpdate(dt);
    SaveState();
}

ScoreId GunSoldierBase::GetScoreId() {
    return m_parameters.haveShield != 0 ? SCORE_GUN_SOLDIER_SHIELD : SCORE_GUN_SOLDIER;
}

/* Defeat: detaches the shield, drops the weapon (pushed forward and up, turned with the enemy and
 * mirrored when the status says so), clears the weapon type, then enters AI state 5 with
 * SE_EN014_GUNVOICE2 unless already there. */
void GunSoldierBase::OnDeath() {
    EnemyStatusCommon::OnDeath();
    if (!m_shield.expired()) {
        m_shield.lock()->Detach();
        m_shield.reset();
    }
    if (m_weapon != 0) {
        float angle = GetRotation().y;
        if (m_enemy->m_status->GetDamageDirection() == DAMAGE_BACK) {
            angle = -angle;
        }
        Vector3 velocity = RotateY(Vector3(0.0f, 20.0f, 10.0f), angle);
        m_weapon->Drop(velocity);
        delete m_weapon;
        m_weapon = 0;
        m_weaponType = 0;
    }
    if (m_appearType != APPEAR_HINSHI) {
        m_appearType = APPEAR_HINSHI;
        PlayVoice(SE_EN014_GUNVOICE2);
    }
    SetMissionTargetVisible(false);
}

void GunSoldierBase::OnRevive() {
    m_recovered = true;
    m_appearType = APPEAR_STAND;
    SetMissionTargetVisible(true);
}

/* A soldier that appears in Hinshi starts with zero HP. It can take damage without attacking. */
void GunSoldierBase::OnAppear() {
    EnemyStatusCommon::OnAppear();
    if (m_appearType == APPEAR_HINSHI) {
#if !defined(VERSION_GUPE8P)
        if (m_targets) {
            m_targets->Disable();
        }
#endif
        SetHinshiCollisionFlags();
        SetLifeStateAttackFlags(false, true);
    }
}

/* Rebuilds the display, then the shield (while m_hasShield is set) and the weapon (for a
 * non-zero weapon type) when they are missing. */
void GunSoldierBase::SetupDisplay() {
    EnemyDispCommon::SetupDisplay();
    if (m_shield.expired() && m_hasShield) {
        m_shield = CreateShield();
    }
    if (m_weapon == 0 && GetWeaponType() != 0) {
        m_weapon = new EnemyWeapon(boost::weak_ptr<CharInfo>(GetCharInfo()),
                                   s_weaponKinds[GetWeaponType()]);
    }
}

/* When the target enters the boundary, try the slot for the soldier's current state.
 * Outside the boundary, a soldier other than HINSHI gets one request for either wait
 * type (radio contact or attack) while the target is closer than 30 m. Moving the weapon
 * with the hand and playing the damage sound are independent of these requests. */
void GunSoldierBase::UpdateDisplay(float dt) {
    EnemyWalkerCommon::UpdateDisplay(dt);
    if (IsInBoundary(m_control->GetTargetPosition())) {
        if (!m_targetInBoundary) {
            if (m_appearType == APPEAR_HINSHI) {
                m_voice.RequestOnce(Voice::SLOT_HINSHI);
            } else if (m_recovered) {
                m_voice.RequestOnce(Voice::SLOT_RECOVERED);
            } else {
                m_voice.RequestOnce(Voice::SLOT_TARGET_ENTERED);
            }
            m_targetInBoundary = true;
        }
    } else {
        if (!m_waitVoiceRequested &&
            GetDistanceSquared(m_control->GetTargetPosition()) < s_reactRangeSquared &&
            m_appearType != APPEAR_HINSHI) {
            int waitType = m_waitPoints[m_waitPointIndex].waitType;
            if (waitType == WAIT_RADIO_CONTACT) {
                m_waitVoiceRequested = true;
                m_voice.RequestOnce(Voice::SLOT_RADIO_CONTACT);
            } else if (waitType == WAIT_ATTACK) {
                m_waitVoiceRequested = true;
                m_voice.RequestOnce(Voice::SLOT_ATTACK);
            }
        }
        m_targetInBoundary = false;
    }
    if (m_weapon != 0) {
        Matrix34 *matrix = m_display->GetMotion()->GetNodeMatrix(0x18);
        m_weapon->SetInvertedMountPose(matrix);
        m_weapon->SetAlpha(GetAlpha());
        m_weapon->Update(dt);
    }
    if (IsDamaged() && !WasDamaged()) {
        PlayVoice(SE_EN013_GUNVOICE1);
    }
}

/* Pass the attack flag to the weapon for this shot, then clear it. */
void GunSoldierBase::OnMotionEvent(EnemyMotionEventArg &event) {
    EnemyDispCommon::OnMotionEvent(event);
    EnemyWeapon *weapon = m_weapon;
    if (weapon != 0 && event.eventId == EnemyMotionEventArg::MOTION_ATTRIBUTE &&
        static_cast<const EnemyMotionAttribute *>(event.payload)->kind ==
            EnemyMotionAttribute::ATTACK) {
        weapon->field_0x0 = field_0x358;
        weapon->Shoot();
        field_0x358 = false;
    }
}

/* Only the HINSHI appear type plays the stumble sound. The handler reports every
 * display event as handled, including unrecognized ones. */
bool GunSoldierBase::OnDisplayEvent(EnemyDisplayEvent *event) {
    if (EnemyDispCommon::OnDisplayEvent(event)) {
        return true;
    }
    switch (event->id) {
    case EnemyDisplayEvent::GUN_SOLDIER_STUMBLE:
        if (m_appearType == APPEAR_HINSHI) {
            PlaySound(SE_EN006_GSTUMBLEDOWN);
        }
        break;
    case EnemyDisplayEvent::GUN_SOLDIER_FOOTSTEP:
        PlaySound(SE_EN011_GUNFOOTSTEP);
        PlayFootstepEffect();
        break;
    case EnemyDisplayEvent::GUN_SOLDIER_LANDING:
        Vibration::StartWithPos(10, &GetPosition(), Vibration::PAD_ALL);
        PlaySound(SE_EN012_GUNLANDING);
        break;
    }
    return true;
}

/* Weapon type 0 means no weapon. Types 1 to 6 index s_weaponKinds. The AI
 * records its attack choice in field_0x344. */
float GunSoldierBase::GetMaxHp() const {
    return EnemyParamCommon::GetMaxHp();
}

int GunSoldierBase::fn_8017E14C() const {
    return fn_8018019C();
}

int GunSoldierBase::fn_8017EE98() {
    int result = 3;
    switch (GetWeaponType()) {
    case 0:
    case 1:
    case 2:
        break;
    case 3:
    case 4:
    case 5:
    case 6:
        if (m_hasShield) {
            result = 5;
        } else {
            result = 4;
        }
        break;
    }
    return result;
}

int GunSoldierBase::fn_8019B4C8() {
    return 15;
}

int GunSoldierBase::fn_8018019C() const {
    int result = 0;
    switch (GetWeaponType()) {
    case 0:
    case 1:
    case 2:
        break;
    case 3:
    case 4:
    case 5:
    case 6:
        if (m_hasShield) {
            result = 2;
        } else {
            result = 1;
        }
        break;
    }
    return result;
}

int GunSoldierBase::fn_8017FA78() {
    int result = -1;
    switch (GetWeaponType()) {
    case 0:
        if (field_0x344 == 0) {
            result = 19;
        } else {
            result = 20;
        }
        break;
    case 1:
        result = 21;
        break;
    case 2:
        if (m_hasShield) {
            result = 24;
        } else if (field_0x344 == 0) {
            result = 22;
        } else {
            result = 23;
        }
        break;
    case 3:
        if (m_hasShield) {
            result = 27;
        } else if (field_0x344 == 0) {
            result = 25;
        } else {
            result = 26;
        }
        break;
    case 4:
        if (m_hasShield) {
            result = 30;
        } else if (field_0x344 == 0) {
            result = 28;
        } else {
            result = 29;
        }
        break;
    case 5:
        result = 31;
        break;
    case 6:
        result = 32;
        break;
    }
    return result;
}

int GunSoldierBase::fn_8019B4D0() const {
    return field_0x357 ? 7 : 8;
}

int GunSoldierBase::fn_80180C58() const {
    return field_0x357 ? 11 : 12;
}

int GunSoldierBase::fn_8019B4D8() {
    return 33;
}

int GunSoldierBase::GetWaitActMotion(WaitActPointIndex index) {
    int result = 0;
    switch (m_waitPoints[index].waitType) {
    case WAIT_RADIO_CONTACT:
        result = 6;
        break;
    case WAIT_ATTACK:
        result = m_parameter->fn_8017FA78();
        break;
    case WAIT_HIDE:
        result = 34;
        break;
    case WAIT_KAMAE:
        result = fn_8017E14C();
        break;
    }
    return result;
}

WaitActMoveType GunSoldierBase::GetWaitActMoveType() {
    WaitActMoveType result = WAIT_ACT_MOVE_STAND;
    switch (m_appearType) {
    case APPEAR_STAND:
        break;
    case APPEAR_LINEAR_MOVE:
        result = WAIT_ACT_MOVE_LINEAR;
        break;
    case APPEAR_TRIANGLE_MOVE:
        result = WAIT_ACT_MOVE_TRIANGLE;
        break;
    case APPEAR_RANDOM_MOVE:
        result = WAIT_ACT_MOVE_RANDOM;
        break;
    case APPEAR_OFFSET:
    case APPEAR_HINSHI:
        break;
    }
    return result;
}

/* Hit handling while the shield is held, skipped while defeated: a bullet from within a quarter
 * turn of the enemy's facing is blocked before the shield takes any damage. Other attacks
 * except dashes damage the shield. At zero HP it detaches. The last check records whether
 * to use the front damage motion (field_0x357). */
void GunSoldierBase::OnDamage(AttackCallbackParam *param) {
    if (m_appearType == APPEAR_HINSHI) {
        return;
    }
    m_recovered = false;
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
        EnemyStatusCommon::OnDamage(param);
    } else {
        EnemyStatusCommon::OnDamage(param);
    }
    if (m_status->GetDamageDirection() == DAMAGE_FRONT) {
        field_0x357 = true;
    } else {
        field_0x357 = false;
    }
}

/* The model part of the shield. */
static const EnemyModelPartDesc s_shieldParts[1] = {{2, -1}};

/* Attach the shield to frame 0x1C on the soldier. */
boost::weak_ptr<EnemyShield> GunSoldierBase::CreateShield() {
    boost::weak_ptr<EnemyShield> shield =
        EnemyShield::Create(this, EnemyModelDesc(s_shieldParts, 1), 0x1C);
    return shield;
}

void GunSoldierBase::SetHinshiCollisionFlags() {
    EnemyStatusCommon::m_charaColli.SetRangeFlags(HINSHI_COLLISION_FLAGS);
}

void GunSoldierBase::ResetCollisionFlags() {
    EnemyStatusCommon::m_charaColli.SetRangeFlags(g_enemyCollisionFlags[0]);
}

/* Saves the soldier's condition in the owner for the next call to LoadSetData. */
void GunSoldier::SaveState() {
    SetAdapter *owner = TEnemySetTask::m_owner;
    if (owner == 0) {
        return;
    }
    if (owner->m_adapterState == 0) {
        return;
    }
    STemporaryData *data = static_cast<STemporaryData *>(owner->m_adapterState);
    if (data == 0) {
        return;
    }
    if (m_appearType == APPEAR_HINSHI) {
        data->state = STemporaryData::HINSHI;
    } else if (m_recovered) {
        data->state = STemporaryData::RECOVERED;
    } else {
        data->state = STemporaryData::NORMAL;
    }
}

void GunSoldier::fn_801971FC() {
    if (TEnemySetTask::m_owner != 0) {
        TEnemySetTask::m_owner->KeepState();
    }
}

static const char *s_weaponLabels[7] = {
    "Weapon : NONE",  "Weapon : KNIFE",   "Weapon : GUN",     "Weapon : MACHINEGUN",
    "Weapon : RIFLE", "Weapon : GRENADE", "Weapon : MISSILE",
};

static const char *s_appearTypeLabels[6] = {
    "AppearType : STAND",       "AppearType : LINEAR_MOVE", "AppearType : TRIANGLE_MOVE",
    "AppearType : RANDOM_MOVE", "AppearType : OFFSETPOS",   "AppearType : HINSHI",
};

static const char *s_waitTypeLabels[4] = {
    "WaitType : RADIO_CONTACT",
    "WaitType : ATTACK",
    "WaitType : HIDE",
    "WaitType : KAMAE",
};

/* The label that GetGunSoldierParamLabel builds. */
static char s_label[0x80];

/* Label callback of the HaveShield to Pos2_MoveSpeedRatio entries (name inferred). AppearType's own
 * label records its value; the other entries are named for that appear type: HINSHI (5) turns
 * HaveShield into the motion direction and hides the weapon, RANDOM_MOVE renames the position 0
 * entries and position 1's wait time (Rand_..., RandomMoveRange), OFFSETPOS shows the offset as
 * position 1's X, Z and Y, LINEAR_MOVE and TRIANGLE_MOVE keep the names of the entries they use
 * (position 2's only for TRIANGLE_MOVE), STAND names position 0's wait type Stnd_..., and the
 * entries an appear type does not use get an empty label. */
const char *GetGunSoldierParamLabel(GadgetParamCursor *cursor) {
    static int s_appearType = GunSoldierBase::APPEAR_STAND;
    switch (cursor->m_index) {
    case 7:
        if (s_appearType != GunSoldierBase::APPEAR_HINSHI) {
            return cursor->m_params[cursor->m_index].name;
        }
        sprintf(s_label, "MotDir : %s", cursor->m_value != 0 ? "Lower" : "Upper");
        return s_label;
    case 8:
        if (s_appearType == GunSoldierBase::APPEAR_HINSHI) {
            break;
        }
        return s_weaponLabels[cursor->m_value];
    case 9:
        s_appearType = cursor->m_value;
        return s_appearTypeLabels[cursor->m_value];
    case 10:
        if (s_appearType == GunSoldierBase::APPEAR_RANDOM_MOVE) {
            sprintf(s_label, "Rand_%s", s_waitTypeLabels[cursor->m_value]);
        } else if (s_appearType == GunSoldierBase::APPEAR_LINEAR_MOVE ||
                   s_appearType == GunSoldierBase::APPEAR_TRIANGLE_MOVE) {
            sprintf(s_label, "Pos0_%s", s_waitTypeLabels[cursor->m_value]);
        } else {
            sprintf(s_label, "Stnd_%s", s_waitTypeLabels[cursor->m_value]);
        }
        return s_label;
    case 11:
        if (s_appearType == GunSoldierBase::APPEAR_LINEAR_MOVE ||
            s_appearType == GunSoldierBase::APPEAR_TRIANGLE_MOVE ||
            s_appearType == GunSoldierBase::APPEAR_RANDOM_MOVE) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 12:
        if (s_appearType == GunSoldierBase::APPEAR_RANDOM_MOVE) {
            return "Rand_MoveSpeedRatio";
        }
        if (s_appearType == GunSoldierBase::APPEAR_LINEAR_MOVE ||
            s_appearType == GunSoldierBase::APPEAR_TRIANGLE_MOVE) {
            return "Pos0_MoveSpeedRatio";
        }
        break;
    case 13:
    case 14:
        if (s_appearType == GunSoldierBase::APPEAR_LINEAR_MOVE ||
            s_appearType == GunSoldierBase::APPEAR_TRIANGLE_MOVE ||
            s_appearType == GunSoldierBase::APPEAR_OFFSET) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 15:
        if (s_appearType == GunSoldierBase::APPEAR_LINEAR_MOVE ||
            s_appearType == GunSoldierBase::APPEAR_TRIANGLE_MOVE) {
            sprintf(s_label, "Pos1_%s", s_waitTypeLabels[cursor->m_value]);
            return s_label;
        }
        break;
    case 16:
        if (s_appearType == GunSoldierBase::APPEAR_RANDOM_MOVE) {
            return "RandomMoveRange";
        }
        if (s_appearType == GunSoldierBase::APPEAR_OFFSET) {
            return "Pos1_Y";
        }
        if (s_appearType == GunSoldierBase::APPEAR_LINEAR_MOVE ||
            s_appearType == GunSoldierBase::APPEAR_TRIANGLE_MOVE) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 17:
        if (s_appearType == GunSoldierBase::APPEAR_LINEAR_MOVE ||
            s_appearType == GunSoldierBase::APPEAR_TRIANGLE_MOVE) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 18:
    case 19:
    case 21:
        if (s_appearType == GunSoldierBase::APPEAR_TRIANGLE_MOVE) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 22:
        if (s_appearType == GunSoldierBase::APPEAR_TRIANGLE_MOVE) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 20:
        if (s_appearType == GunSoldierBase::APPEAR_TRIANGLE_MOVE) {
            sprintf(s_label, "Pos2_%s", s_waitTypeLabels[cursor->m_value]);
            return s_label;
        }
        break;
    }
    return "";
}

GunSoldier::GunSoldier(Task *parent, SetAdapter *owner)
    : EnemyTemplate<GunSoldierBase, GunSoldierAI>(parent, owner) {
    SetEnemy(this);
    m_name = s_name;
    fn_801971FC();
}

GunSoldier::~GunSoldier() {
    SaveState();
}

/* Registers the data file for the current stage. */
extern "C" void fn_80196B04() {
    char path[0x20];
    sprintf(path, "enemy/GunSoldierData_%s.one", s_stageNames[GetGunSoldierDataIndex()]);
    ResourceManager *resources = ResourceManager::Instance();
    resources->Register(RESOURCE_GUN_SOLDIER, new ResourceOneFile(path, false));
}

extern "C" void fn_80196ADC() {
    ResourceManager::Instance()->Remove(RESOURCE_GUN_SOLDIER);
}

void GunSoldier::Create(SetAdapter *owner) {
    new GunSoldier(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy), owner);
}

GadgetParamInfo lbl_805383A0[] = {
    {PARAM_SINGLE, "MoveRange", 0, 0, 0, 200.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchRange", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchAngle", 0, 0, 0, 0.0f, -360.0f, 360.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchWidth", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeight", 0, 0, 0, 100.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "SearchHeightOffset", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINT32, "HaveShield", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetGunSoldierParamLabel, 0},
    {PARAM_SINT32, "WeaponType", 0, 0, 6, 0.0f, 0.0f, 0.0f, GetGunSoldierParamLabel, 0},
    {PARAM_SINT32, "AppearType", 0, 0, 5, 0.0f, 0.0f, 0.0f, GetGunSoldierParamLabel, 0},
    {PARAM_SINT32, "Pos0_WaitType", 0, 0, 3, 0.0f, 0.0f, 0.0f, GetGunSoldierParamLabel, 0},
    {PARAM_SINGLE, "Pos0_WaitSec", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetGunSoldierParamLabel, 0},
    {PARAM_SINGLE, "Pos0_MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetGunSoldierParamLabel,
     0},
    {PARAM_SINGLE, "Pos1_X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetGunSoldierParamLabel, 0},
    {PARAM_SINGLE, "Pos1_Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetGunSoldierParamLabel, 0},
    {PARAM_SINT32, "Pos1_WaitType", 0, 0, 3, 0.0f, 0.0f, 0.0f, GetGunSoldierParamLabel, 0},
    {PARAM_SINGLE, "Pos1_WaitSec", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetGunSoldierParamLabel, 0},
    {PARAM_SINGLE, "Pos1_MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetGunSoldierParamLabel,
     0},
    {PARAM_SINGLE, "Pos2_X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetGunSoldierParamLabel, 0},
    {PARAM_SINGLE, "Pos2_Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetGunSoldierParamLabel, 0},
    {PARAM_SINT32, "Pos2_WaitType", 0, 0, 3, 0.0f, 0.0f, 0.0f, GetGunSoldierParamLabel, 0},
    {PARAM_SINGLE, "Pos2_WaitSec", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetGunSoldierParamLabel, 0},
    {PARAM_SINGLE, "Pos2_MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetGunSoldierParamLabel,
     0},
    {PARAM_END},
};

const char *GunSoldier::s_name = "GunSoldier";

GadgetTypeInfo lbl_80538760 = {
    "GUN_SOLDIER", fn_80196B04, fn_80196ADC, GunSoldier::Create, 0, 0, 0x64, 2, 0, 5, lbl_805383A0,
};

} // namespace GunSoldier
