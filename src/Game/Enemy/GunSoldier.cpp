/* GunSoldier::GunSoldierBase, the GUN_SOLDIER enemy, and its task GunSoldier::GunSoldier (class
 * names from RTTI); original filename unknown. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). GadgetTypeInfo.h comes first: the unit's .rodata
 * starts with the type names of NumEdit.h, which it includes (USA (GUPE8P) 0x804CA768), and the
 * zero templates of ToRwV3d.h and the type names of CharaColliBase.h, which come with GunSoldier.h,
 * follow them. */
#include "Game/Enemy/EnemyFile.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Enemy/GunSoldier.h"
#include "Game/Enemy/EnemyTarget.h"
#include "Game/Enemy/EnemyCtrlFunc.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Motion/MotionSequence.h"
#include <cstdio>
#include "Game/Set/SetAdapter.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Enemy/EnemyManager.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Resource/ResourceOneFile.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Enemy/EnemyRender.h"
#include "Game/Enemy/EnemyModel.h"
#include "Game/Enemy/EnemyMotion.h"
#include "Game/Enemy/EnemyMotionId.h"
#include "Game/Enemy/EnemyNode.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include <cmath>

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

namespace GunSoldier {

static const int HINSHI_COLLISION_FLAGS = 0x200201;

/* The stages' names in the data files' names, by GunSoldierData. GetGunSoldierDataIndex never
 * returns the ones of densi and jungl, and nothing uses the last name. */
static const char *s_stageNames[9] = {
    "ark00", "ark50", "citii", "densi", "iseki", "jungl", "kichi", "nazca", "ark00",
};

// Outside the search boundary, the target must be within this range for messages 0 and 1.
static const float s_reactRangeSquared = MetersToUnits(30.0f) * MetersToUnits(30.0f);

/* The motion sequences of the enemy, in the order of its MOTION_ constants (names inferred). */
const MotionSequenceEntry s_waitMotions[1] = {
    {SOLDIERGUN_ALERTA, -1, -1, 30, MOTION_LOOP},
};
const MotionSequenceEntry s_waitGunMotions[1] = {
    {SOLDIERGUN_ALERTB, -1, -1, 30, MOTION_LOOP},
};
const MotionSequenceEntry s_waitShieldMotions[1] = {
    {SOLDIERGUN_ALERTC, -1, -1, 30, MOTION_LOOP},
};
const MotionSequenceEntry s_moveMotions[2] = {
    {SOLDIERGUN_RUNA, -1, -1, 30, MOTION_ONCE},
    {SOLDIERGUN_RUNA, -1, -1, 0, MOTION_LOOP},
};
const MotionSequenceEntry s_moveGunMotions[2] = {
    {SOLDIERGUN_RUNB, -1, -1, 30, MOTION_ONCE},
    {SOLDIERGUN_RUNB, -1, -1, 0, MOTION_LOOP},
};
const MotionSequenceEntry s_moveShieldMotions[2] = {
    {SOLDIERGUN_RUNC, -1, -1, 30, MOTION_ONCE},
    {SOLDIERGUN_RUNC, -1, -1, 0, MOTION_LOOP},
};
const MotionSequenceEntry s_radioContactMotions[2] = {
    {SOLDIERGUN_TALK, -1, -1, 30, MOTION_ONCE},
    {SOLDIERGUN_TALK, -1, -1, 0, MOTION_LOOP},
};
const MotionSequenceEntry s_damageFrontMotions[4] = {
    {SOLDIERGUN_DAMAGE0, -1, 14, 0, MOTION_ONCE},
    {SOLDIERGUN_DAMAGE0, 14, 15, 0, MOTION_LOOP_IN_AIR},
    {SOLDIERGUN_DAMAGE0, 15, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_RECHALLENGE0, -1, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_damageBackMotions[4] = {
    {SOLDIERGUN_DAMAGE1, -1, 14, 0, MOTION_ONCE},
    {SOLDIERGUN_DAMAGE1, 14, 15, 0, MOTION_LOOP_IN_AIR},
    {SOLDIERGUN_DAMAGE1, 15, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_RECHALLENGE1, -1, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_hinshiFrontMotions[2] = {
    {SOLDIERGUN_DEAD0, -1, -1, 30, MOTION_ONCE},
    {SOLDIERGUN_DEAD0, -1, -1, 0, MOTION_LOOP},
};
const MotionSequenceEntry s_hinshiBackMotions[2] = {
    {SOLDIERGUN_DEAD1, -1, -1, 30, MOTION_ONCE},
    {SOLDIERGUN_DEAD1, -1, -1, 0, MOTION_LOOP},
};
const MotionSequenceEntry s_deadFrontMotions[3] = {
    {SOLDIERGUN_DAMAGE0, -1, 14, 0, MOTION_ONCE},
    {SOLDIERGUN_DAMAGE0, 14, 15, 0, MOTION_LOOP_IN_AIR},
    {SOLDIERGUN_DAMAGE0, 15, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_deadBackMotions[3] = {
    {SOLDIERGUN_DAMAGE1, -1, 14, 0, MOTION_ONCE},
    {SOLDIERGUN_DAMAGE1, 14, 15, 0, MOTION_LOOP_IN_AIR},
    {SOLDIERGUN_DAMAGE1, 15, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_thanksMotions[1] = {
    {SOLDIERGUN_RECOVER, -1, -1, 20, MOTION_ONCE},
};
const MotionSequenceEntry s_thanksLoopMotions[1] = {
    {SOLDIERGUN_RECOVERLOOP, -1, -1, 10, MOTION_LOOP},
};
const MotionSequenceEntry s_fallMotions[2] = {
    {SOLDIERGUN_FALL, -1, -1, 30, MOTION_LOOP_IN_AIR},
    {SOLDIERGUN_LANDING, -1, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_unusedWaitMotions[1] = {
    {SOLDIERGUN_ALERTA, -1, -1, 30, MOTION_ONCE},
};
const MotionSequenceEntry s_unusedWaitGunMotions[1] = {
    {SOLDIERGUN_ALERTB, -1, -1, 30, MOTION_ONCE},
};
const MotionSequenceEntry s_unusedWaitShieldMotions[1] = {
    {SOLDIERGUN_ALERTC, -1, -1, 30, MOTION_ONCE},
};
const MotionSequenceEntry s_grappleAMotions[1] = {
    {SOLDIERGUN_SHOTGRAPPLEA, -1, -1, 30, MOTION_ONCE},
};
const MotionSequenceEntry s_grappleBMotions[1] = {
    {SOLDIERGUN_SHOTGRAPPLEB, -1, -1, 30, MOTION_ONCE},
};
const MotionSequenceEntry s_knifeAttackMotions[1] = {
    {SOLDIERGUN_SHOTSWORD0, -1, -1, 30, MOTION_ONCE},
};
const MotionSequenceEntry s_handGunAttackAMotions[4] = {
    {SOLDIERGUN_SHOTGUN0APRE, -1, -1, 10, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN0APRE, 10, -1, 30, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN0A, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_ALERTA, -1, -1, 30, MOTION_ONCE},
};
const MotionSequenceEntry s_handGunAttackBMotions[4] = {
    {SOLDIERGUN_SHOTGUN0BPRE, -1, -1, 10, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN0BPRE, 10, -1, 30, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN0B, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_ALERTB, -1, -1, 30, MOTION_ONCE},
};
const MotionSequenceEntry s_handGunAttackShieldMotions[4] = {
    {SOLDIERGUN_SHOTGUN0SHIELDPRE, -1, -1, 10, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN0SHIELDPRE, 10, -1, 30, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN0SHIELD, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_ALERTC, -1, -1, 30, MOTION_ONCE},
};
const MotionSequenceEntry s_machineGunAttackAMotions[6] = {
    {SOLDIERGUN_SHOTGUN1APRE, -1, -1, 10, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN1APRE, 10, -1, 30, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN1A, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN1A, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN1A, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN1A, -1, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_machineGunAttackBMotions[6] = {
    {SOLDIERGUN_SHOTGUN1BPRE, -1, -1, 10, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN1BPRE, 10, -1, 30, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN1B, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN1B, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN1B, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN1B, -1, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_machineGunAttackShieldMotions[6] = {
    {SOLDIERGUN_SHOTGUN1SHIELDPRE, -1, -1, 10, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN1SHIELDPRE, 10, -1, 30, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN1SHIELD, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN1SHIELD, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN1SHIELD, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN1SHIELD, -1, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_rifleAttackAMotions[10] = {
    {SOLDIERGUN_SHOTGUN2APRE, -1, -1, 10, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN2APRE, 10, -1, 30, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN2A, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN2A, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN2A, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN2A, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN2A, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN2A, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN2A, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN2A, -1, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_rifleAttackBMotions[10] = {
    {SOLDIERGUN_SHOTGUN2BPRE, -1, -1, 10, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN2BPRE, 10, -1, 30, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN2B, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN2B, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN2B, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN2B, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN2B, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN2B, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN2B, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN2B, -1, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_rifleAttackShieldMotions[11] = {
    {SOLDIERGUN_SHOTGUN2SHIELDPRE, -1, -1, 10, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN2SHIELDPRE, 10, -1, 30, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN2SHIELD, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN2SHIELD, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN2SHIELD, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN2SHIELD, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN2SHIELD, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN2SHIELD, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN2SHIELD, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN2SHIELD, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_SHOTGUN2SHIELD, -1, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_grenadeAttackMotions[4] = {
    {SOLDIERGUN_SHOTCANNON0APRE, -1, -1, 10, MOTION_ONCE},
    {SOLDIERGUN_SHOTCANNON0APRE, 10, -1, 30, MOTION_ONCE},
    {SOLDIERGUN_SHOTCANNON0A, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_ALERTA, -1, -1, 30, MOTION_ONCE},
};
const MotionSequenceEntry s_missileAttackMotions[4] = {
    {SOLDIERGUN_SHOTLOCKON0APRE, -1, -1, 10, MOTION_ONCE},
    {SOLDIERGUN_SHOTLOCKON0APRE, 10, -1, 30, MOTION_ONCE},
    {SOLDIERGUN_SHOTLOCKON0A, -1, -1, 0, MOTION_ONCE},
    {SOLDIERGUN_ALERTA, -1, -1, 30, MOTION_ONCE},
};
const MotionSequenceEntry s_guardMotions[2] = {
    {SOLDIERGUN_GUARD, -1, -1, 10, MOTION_ONCE},
    {SOLDIERGUN_GUARD, -1, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_hideMotions[1] = {
    {SOLDIERGUN_HIDEGUN0A, -1, -1, 30, MOTION_ONCE},
};
const MotionSequence s_motionSequences[35] = {
    {s_waitMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_waitGunMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_waitShieldMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_moveMotions, 2, NEXT_SEQUENCE_DEFAULT},
    {s_moveGunMotions, 2, NEXT_SEQUENCE_DEFAULT},
    {s_moveShieldMotions, 2, NEXT_SEQUENCE_DEFAULT},
    {s_radioContactMotions, 2, NEXT_SEQUENCE_DEFAULT},
    {s_damageFrontMotions, 4, NEXT_SEQUENCE_DEFAULT},
    {s_damageBackMotions, 4, NEXT_SEQUENCE_DEFAULT},
    {s_hinshiFrontMotions, 2, NEXT_SEQUENCE_DEFAULT},
    {s_hinshiBackMotions, 2, NEXT_SEQUENCE_DEFAULT},
    {s_deadFrontMotions, 3, NEXT_SEQUENCE_DEFAULT},
    {s_deadBackMotions, 3, NEXT_SEQUENCE_DEFAULT},
    {s_thanksMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_thanksLoopMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_fallMotions, 2, NEXT_SEQUENCE_DEFAULT},
    {s_unusedWaitMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_unusedWaitGunMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_unusedWaitShieldMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_grappleAMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_grappleBMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_knifeAttackMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_handGunAttackAMotions, 4, NEXT_SEQUENCE_DEFAULT},
    {s_handGunAttackBMotions, 4, NEXT_SEQUENCE_DEFAULT},
    {s_handGunAttackShieldMotions, 4, NEXT_SEQUENCE_DEFAULT},
    {s_machineGunAttackAMotions, 6, NEXT_SEQUENCE_DEFAULT},
    {s_machineGunAttackBMotions, 6, NEXT_SEQUENCE_DEFAULT},
    {s_machineGunAttackShieldMotions, 6, NEXT_SEQUENCE_DEFAULT},
    {s_rifleAttackAMotions, 10, NEXT_SEQUENCE_DEFAULT},
    {s_rifleAttackBMotions, 10, NEXT_SEQUENCE_DEFAULT},
    {s_rifleAttackShieldMotions, 11, NEXT_SEQUENCE_DEFAULT},
    {s_grenadeAttackMotions, 4, NEXT_SEQUENCE_DEFAULT},
    {s_missileAttackMotions, 4, NEXT_SEQUENCE_DEFAULT},
    {s_guardMotions, 2, NEXT_SEQUENCE_DEFAULT},
    {s_hideMotions, 1, NEXT_SEQUENCE_DEFAULT},
};
const MotionSequenceTable s_motionTable = {s_motionSequences, 35};

/* The EnemyWeapon kind for each weapon type (0 has no weapon). */
static const Weapon::Kind::Id s_weaponKinds[7] = {
    Weapon::Kind::None,           Weapon::Kind::SurvivalKnife, Weapon::Kind::HandGun,
    Weapon::Kind::SubMachineGun,  Weapon::Kind::AutoRifle,     Weapon::Kind::Grenade,
    Weapon::Kind::AntiTankMissile};

GunSoldierBase::GunSoldierBase()
    : SoldierCommonBase(ENEMY_GUN_SOLDIER), m_weapon(0), m_targetInBoundary(false),
      m_waitVoiceRequested(false), m_recovered(false), m_hitFromFront(false), m_aimAtPlayer(false) {
    SetEnemy(this);
    SetMotionTable(&s_motionTable);
    m_attackVariant = ATTACK_VARIANT_A;
}

/* Release the shield model before deleting the weapon. */
GunSoldierBase::~GunSoldierBase() {
    if (!m_shield.expired()) {
        m_shield.lock()->Release();
        m_shield.reset();
    }
    if (m_weapon) {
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
    Clamp<int>(m_parameters.weaponType, WEAPON_NONE, WEAPON_MISSILE);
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
        if (data) {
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
        if (data) {
            if (m_appearType == APPEAR_HINSHI) {
                data->state = STemporaryData::HINSHI;
            }
            owner->SetState(data);
        }
    }
    if (m_appearType == APPEAR_HINSHI) {
        m_hitFromFront = m_hasShield ? true : false;
        m_hasShield = false;
        m_weaponType = WEAPON_NONE;
        m_parameters.weaponType = WEAPON_NONE;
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
        if (m_weapon) {
            m_weapon->Hide();
        }
        m_status->SetHidden(true);
        m_status->SetAppeared(false);
        return;
    }
    if (m_weapon) {
        m_weapon->Show();
    }
    m_status->SetHidden(false);
    m_status->SetAppeared(true);
}

/* Attaches the eye model to the soldier's head. */
void GunSoldierBase::CreateRender() {
    EnemyModelPartDesc parts[2] = {{GunSoldierFile::SOLDIERGUN_DFF, -1},
                                   {GunSoldierFile::SOLDIERGUNEYE_DFF, GunSoldierNode::HEAD}};
    ResourceManager *resources = ResourceManager::Instance();
    int key = m_resourceKey;
    unsigned int boneId = resources->GetBoneId(key, GunSoldierFile::SOLDIERGUN_BON);
    u32 motionId = resources->GetMotionId(key, GunSoldierFile::GUNSOLDIER_MTP);
    m_render = EnemyRender::Create(key, EnemyModelDesc(parts, 2), boneId, motionId);
}

void GunSoldierBase::SetupStatus() {
    EnemyStatusCommon::SetupStatus();
    if (m_appearType == APPEAR_HINSHI) {
        m_hp = 0.0f;
        m_deadFlag.Reset(true);
        /* In the USA versions (GUPE8P and SLUS-21261) the base call above creates the targets. The
         * others defer both creation and disabling to OnAppear. */
#if defined(VERSION_GUPE8P) || defined(VERSION_SLUS_212_61)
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
    if (m_weapon) {
        float angle = GetRotation().y;
        if (m_enemy->m_status->GetDamageDirection() == DAMAGE_BACK) {
            angle = -angle;
        }
        Vector3 velocity = RotateY(Vector3(0.0f, 20.0f, 10.0f), angle);
        m_weapon->Drop(velocity);
        delete m_weapon;
        m_weapon = 0;
        m_weaponType = WEAPON_NONE;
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
#if !defined(VERSION_GUPE8P) && !defined(VERSION_SLUS_212_61)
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
    if (!m_weapon && GetWeaponType() != WEAPON_NONE) {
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
    if (m_weapon) {
        Matrix34 *matrix = m_display->GetMotion()->GetNodeMatrix(GunSoldierNode::RIGHT_HAND);
        m_weapon->SetInvertedMountPose(matrix);
        m_weapon->SetAlpha(GetAlpha());
        m_weapon->Update(dt);
    }
    if (IsDamaged() && !WasDamaged()) {
        PlayVoice(SE_EN013_GUNVOICE1);
    }
}

/* Clear the aiming request after each call to Shoot, even if the weapon did not fire. */
void GunSoldierBase::OnMotionEvent(EnemyMotionEventArg &event) {
    EnemyDispCommon::OnMotionEvent(event);
    EnemyWeapon *weapon = m_weapon;
    if (weapon && event.eventId == MOTION_EVENT_ATTRIBUTE &&
        static_cast<const EnemyMotionAttribute *>(event.payload)->kind ==
            EnemyMotionAttribute::ATTACK) {
        weapon->m_aimAtPlayer = m_aimAtPlayer;
        weapon->Shoot();
        m_aimAtPlayer = false;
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

float GunSoldierBase::GetMaxHp() const {
    return EnemyParamCommon::GetMaxHp();
}

int GunSoldierBase::GetWaitMotion() const {
    return GetCautionMotion();
}

int GunSoldierBase::GetMoveMotion() {
    int result = MOTION_MOVE;
    switch (GetWeaponType()) {
    case WEAPON_NONE:
    case WEAPON_KNIFE:
    case WEAPON_GUN:
        break;
    case WEAPON_MACHINEGUN:
    case WEAPON_RIFLE:
    case WEAPON_GRENADE:
    case WEAPON_MISSILE:
        if (m_hasShield) {
            result = MOTION_MOVE_SHIELD;
        } else {
            result = MOTION_MOVE_GUN;
        }
        break;
    }
    return result;
}

int GunSoldierBase::GetFallMotion() {
    return MOTION_FALL;
}

int GunSoldierBase::GetCautionMotion() const {
    int result = MOTION_WAIT;
    switch (GetWeaponType()) {
    case WEAPON_NONE:
    case WEAPON_KNIFE:
    case WEAPON_GUN:
        break;
    case WEAPON_MACHINEGUN:
    case WEAPON_RIFLE:
    case WEAPON_GRENADE:
    case WEAPON_MISSILE:
        if (m_hasShield) {
            result = MOTION_WAIT_SHIELD;
        } else {
            result = MOTION_WAIT_GUN;
        }
        break;
    }
    return result;
}

/* For attacks with A and B motions, the AI picks one by storing the low bit of the frame counter
 * in m_attackVariant. */
int GunSoldierBase::GetAttackMotion() {
    int result = -1;
    switch (GetWeaponType()) {
    case WEAPON_NONE:
        if (m_attackVariant == ATTACK_VARIANT_A) {
            result = MOTION_GRAPPLE_A;
        } else {
            result = MOTION_GRAPPLE_B;
        }
        break;
    case WEAPON_KNIFE:
        result = MOTION_KNIFE_ATTACK;
        break;
    case WEAPON_GUN:
        if (m_hasShield) {
            result = MOTION_HAND_GUN_ATTACK_SHIELD;
        } else if (m_attackVariant == ATTACK_VARIANT_A) {
            result = MOTION_HAND_GUN_ATTACK_A;
        } else {
            result = MOTION_HAND_GUN_ATTACK_B;
        }
        break;
    case WEAPON_MACHINEGUN:
        if (m_hasShield) {
            result = MOTION_MACHINE_GUN_ATTACK_SHIELD;
        } else if (m_attackVariant == ATTACK_VARIANT_A) {
            result = MOTION_MACHINE_GUN_ATTACK_A;
        } else {
            result = MOTION_MACHINE_GUN_ATTACK_B;
        }
        break;
    case WEAPON_RIFLE:
        if (m_hasShield) {
            result = MOTION_RIFLE_ATTACK_SHIELD;
        } else if (m_attackVariant == ATTACK_VARIANT_A) {
            result = MOTION_RIFLE_ATTACK_A;
        } else {
            result = MOTION_RIFLE_ATTACK_B;
        }
        break;
    case WEAPON_GRENADE:
        result = MOTION_GRENADE_ATTACK;
        break;
    case WEAPON_MISSILE:
        result = MOTION_MISSILE_ATTACK;
        break;
    }
    return result;
}

int GunSoldierBase::GetDamageMotion() const {
    return m_hitFromFront ? MOTION_DAMAGE_FRONT : MOTION_DAMAGE_BACK;
}

int GunSoldierBase::GetDeadMotion() const {
    return m_hitFromFront ? MOTION_DEAD_FRONT : MOTION_DEAD_BACK;
}

int GunSoldierBase::GetGuardMotion() {
    return MOTION_GUARD;
}

int GunSoldierBase::GetWaitActMotion(WaitActPointIndex index) {
    int result = MOTION_WAIT;
    switch (m_waitPoints[index].waitType) {
    case WAIT_RADIO_CONTACT:
        result = MOTION_RADIO_CONTACT;
        break;
    case WAIT_ATTACK:
        result = m_parameter->GetAttackMotion();
        break;
    case WAIT_HIDE:
        result = MOTION_HIDE;
        break;
    case WAIT_KAMAE:
        result = GetWaitMotion();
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
 * turn of the enemy's facing is blocked before the shield takes any damage. Other attacks except
 * dashes damage the shield. At zero HP it detaches. The last check records whether to use the front
 * damage motion (m_hitFromFront). */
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
        m_hitFromFront = true;
    } else {
        m_hitFromFront = false;
    }
}

/* The model part of the shield. */
static const EnemyModelPartDesc s_shieldParts[1] = {{GunSoldierFile::SHIELDGUN_DFF, -1}};

/* Attach the shield to the soldier's left hand. */
boost::weak_ptr<EnemyShield> GunSoldierBase::CreateShield() {
    boost::weak_ptr<EnemyShield> shield =
        EnemyShield::Create(this, EnemyModelDesc(s_shieldParts, 1), GunSoldierNode::LEFT_HAND);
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
    if (owner && owner->m_adapterState != 0) {
        STemporaryData *data = static_cast<STemporaryData *>(owner->m_adapterState);
        if (data) {
            if (m_appearType == APPEAR_HINSHI) {
                data->state = STemporaryData::HINSHI;
            } else if (m_recovered) {
                data->state = STemporaryData::RECOVERED;
            } else {
                data->state = STemporaryData::NORMAL;
            }
        }
    }
}

void GunSoldier::KeepState() {
    if (TEnemySetTask::m_owner) {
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

/* Label callback of the HaveShield to Pos2_MoveSpeedRatio entries (name inferred). AppearType's own
 * label records its value; the other entries are named for that appear type: HINSHI (5) turns
 * HaveShield into the motion direction and hides the weapon, RANDOM_MOVE renames the position 0
 * entries and position 1's wait time (Rand_..., RandomMoveRange), OFFSETPOS shows the offset as
 * position 1's X, Z and Y, LINEAR_MOVE and TRIANGLE_MOVE keep the names of the entries they use
 * (position 2's only for TRIANGLE_MOVE), STAND names position 0's wait type Stnd_..., and the
 * entries an appear type does not use get an empty label. */
const char *GetGunSoldierParamLabel(GadgetParamCursor *cursor) {
    static int s_appearType = GunSoldierBase::APPEAR_STAND;
    static char s_label[0x80];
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
    KeepState();
}

GunSoldier::~GunSoldier() {
    SaveState();
}

void GunSoldier::Initialize() {
    char path[0x20];
    sprintf(path, "enemy/GunSoldierData_%s.one", s_stageNames[GetGunSoldierDataIndex()]);
    ResourceManager *resources = ResourceManager::Instance();
    resources->Register(RESOURCE_GUN_SOLDIER, new ResourceOneFile(path, false));
}

void GunSoldier::Finalize() {
    ResourceManager::Instance()->Remove(RESOURCE_GUN_SOLDIER);
}

void GunSoldier::Create(SetAdapter *owner) {
    new GunSoldier(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy), owner);
}

static GadgetParamInfo s_paramInfo[] = {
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

/* Descriptor for the "GUN_SOLDIER" gadget type (name inferred). */
GadgetTypeInfo g_gunSoldierGadgetTypeInfo = {
    "GUN_SOLDIER",
    GunSoldier::Initialize,
    GunSoldier::Finalize,
    GunSoldier::Create,
    0,
    0,
    0x64,
    2,
    0,
    5,
    s_paramInfo,
};

} // namespace GunSoldier
