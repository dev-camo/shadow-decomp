/* BkSoldier, the BK_SOLDIER enemy, and its base BkSoldierBase (class names from RTTI); original
 * filename unknown. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
/* The unit's .rodata starts with what these headers produce, in this order: the type names of
 * TNumEdit.h, the zero templates of ToRwV3d.h (USA (GUPE8P) 0x804C882C), which
 * CharaColliBaseCharInfo.h includes through RangeBase.h, the type names of the latter,
 * FrameRotationAxes.h's three axes and the zero template of EffectLauncher.h (0x804C88DC).
 * Matching workaround: the headers' stand-in inline functions (see TNumEdit.h) emit the type
 * names, and EffectLauncher.h is included only for its zero template. Revisit when the original
 * inline functions or their real callers are recovered. */
#include "Game/GadgetParamCursor.h"
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/FrameRotationAxes.h"
#include "Game/BkSoldier.h"

#include <cstdio>
#include "Game/EnemyWeapon.h"
#include "Game/AngleConversion.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharInfo.h"
#include "Game/EffectLauncher.h"
#include "Game/Gadget.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/EnemyCharInfo.h"
#include "Game/CharCommonCommand.h"
#include "Game/ResourceOneFile.h"
#include "Game/GameState.h"
#include "Game/Geometry.h"
#include "Game/EnemyManager.h"
#include "Game/TVehicleBase.h"
#include "Game/Vehicle.h"
#include "Game/VehicleTask.h"
#include "Game/AudioManager.h"
#include "Game/SoundId.h"
#include "Game/EnemyRender.h"
#include "Game/EnemyModel.h"
#include "Game/MotionControl.h"
#include "Game/MotionUtility.h"
#include "Game/VibrationRequest.h"
#include "Game/EnemyShield.h"
#include "Game/Random.h"
#include "Game/EnemyMotion.h"
#include "Game/EnemyMotionId.h"
#include <cmath>

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* The motion sequences of the enemy, in the order of its MOTION_ constants (names inferred). */
const MotionSequenceEntry s_waitMotions[1] = {
    {SOLDIERBK_ALERTA, -1, -1, 30, MOTION_LOOP},
};
const MotionSequenceEntry s_waitGunMotions[1] = {
    {SOLDIERBK_ALERTB, -1, -1, 30, MOTION_LOOP},
};
const MotionSequenceEntry s_waitShieldMotions[1] = {
    {SOLDIERBK_ALERTC, -1, -1, 30, MOTION_LOOP},
};
const MotionSequenceEntry s_moveMotions[1] = {
    {SOLDIERBK_RUNA, -1, -1, 10, MOTION_LOOP},
};
const MotionSequenceEntry s_moveGunMotions[1] = {
    {SOLDIERBK_RUNB, -1, -1, 10, MOTION_LOOP},
};
const MotionSequenceEntry s_moveShieldMotions[1] = {
    {SOLDIERBK_RUNC, -1, -1, 10, MOTION_LOOP},
};
const MotionSequenceEntry s_damageFrontMotions[4] = {
    {SOLDIERBK_DAMAGE0, -1, 14, 0, MOTION_ONCE},
    {SOLDIERBK_DAMAGE0, 14, 15, 0, MOTION_LOOP_IN_AIR},
    {SOLDIERBK_DAMAGE0, 15, -1, 0, MOTION_ONCE},
    {SOLDIERBK_RECHALLENGE0, -1, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_damageBackMotions[4] = {
    {SOLDIERBK_DAMAGE1, -1, 14, 0, MOTION_ONCE},
    {SOLDIERBK_DAMAGE1, 14, 15, 0, MOTION_LOOP_IN_AIR},
    {SOLDIERBK_DAMAGE1, 15, -1, 0, MOTION_ONCE},
    {SOLDIERBK_RECHALLENGE1, -1, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_fallMotions[2] = {
    {SOLDIERBK_FALL, -1, -1, 30, MOTION_LOOP_IN_AIR},
    {SOLDIERBK_LANDING, -1, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_grappleAMotions[2] = {
    {SOLDIERBK_SHOTGRAPPLEAPRE, -1, -1, 30, MOTION_ONCE},
    {SOLDIERBK_SHOTGRAPPLEA, -1, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_grappleBMotions[2] = {
    {SOLDIERBK_SHOTGRAPPLEBPRE, -1, -1, 30, MOTION_ONCE},
    {SOLDIERBK_SHOTGRAPPLEB, -1, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_swordAttackMotions[2] = {
    {SOLDIERBK_SHOTSWORDPRE, -1, -1, 10, MOTION_ONCE},
    {SOLDIERBK_SHOTSWORD, -1, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_gunAttackMotions[4] = {
    {SOLDIERBK_SHOTGUN0PRE, 10, -1, 20, MOTION_ONCE},
    {SOLDIERBK_SHOTGUN0PRE, 10, -1, 30, MOTION_ONCE},
    {SOLDIERBK_SHOTGUN0, -1, -1, 0, MOTION_ONCE},
    {-1, -1, -1, 20, MOTION_ONCE},
};
const MotionSequenceEntry s_vacuumAttackMotions[2] = {
    {SOLDIERBK_SHOTGUN0PRE, -1, -1, 10, MOTION_ONCE},
    {SOLDIERBK_SHOTGUN0PRE, 10, -1, 0, MOTION_LOOP},
};
const MotionSequenceEntry s_guardMotions[2] = {
    {SOLDIERBK_GUARD, -1, -1, 10, MOTION_ONCE},
    {SOLDIERBK_GUARD, -1, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_hideMotions[1] = {
    {SOLDIERBK_ALERTA, -1, -1, 30, MOTION_ONCE},
};
const MotionSequenceEntry s_deadFrontMotions[3] = {
    {SOLDIERBK_DAMAGE0, -1, 14, 0, MOTION_ONCE},
    {SOLDIERBK_DAMAGE0, 14, 15, 0, MOTION_LOOP_IN_AIR},
    {SOLDIERBK_DAMAGE0, 15, -1, 0, MOTION_ONCE},
};
const MotionSequenceEntry s_deadBackMotions[3] = {
    {SOLDIERBK_DAMAGE1, -1, 14, 0, MOTION_ONCE},
    {SOLDIERBK_DAMAGE1, 14, 15, 0, MOTION_LOOP_IN_AIR},
    {SOLDIERBK_DAMAGE1, 15, -1, 0, MOTION_ONCE},
};
const MotionSequence s_motionSequences[18] = {
    {s_waitMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_waitGunMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_waitShieldMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_moveMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_moveGunMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_moveShieldMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_damageFrontMotions, 4, NEXT_SEQUENCE_DEFAULT},
    {s_damageBackMotions, 4, NEXT_SEQUENCE_DEFAULT},
    {s_fallMotions, 2, NEXT_SEQUENCE_DEFAULT},
    {s_grappleAMotions, 2, NEXT_SEQUENCE_DEFAULT},
    {s_grappleBMotions, 2, NEXT_SEQUENCE_DEFAULT},
    {s_swordAttackMotions, 2, NEXT_SEQUENCE_DEFAULT},
    {s_gunAttackMotions, 4, NEXT_SEQUENCE_DEFAULT},
    {s_vacuumAttackMotions, 2, NEXT_SEQUENCE_DEFAULT},
    {s_guardMotions, 2, NEXT_SEQUENCE_DEFAULT},
    {s_hideMotions, 1, NEXT_SEQUENCE_DEFAULT},
    {s_deadFrontMotions, 3, NEXT_SEQUENCE_DEFAULT},
    {s_deadBackMotions, 3, NEXT_SEQUENCE_DEFAULT},
};
const MotionSequenceTable s_motionTable = {s_motionSequences, 18};

/* The model entry (0x805F5250, USA). */
const EnemyModelPartDesc s_soldierParts[1] = {
    {5, -1},
};

/* The shield's model entries (0x805F5254, USA). */
const EnemyModelPartDesc s_soldierShieldParts[2] = {
    {3, -1},
    {4, 0x2345},
};

/* Indexed by the placement's weapon type (USA 0x804C8A68). */
const Weapon::Kind::Id s_weaponKinds[9] = {
    Weapon::Kind::None,      Weapon::Kind::BlackSword,  Weapon::Kind::LightShot,
    Weapon::Kind::FlashShot, Weapon::Kind::BlackBarrel, Weapon::Kind::Splitter,
    Weapon::Kind::VacuumPod, Weapon::Kind::HeavyShot,   Weapon::Kind::RingShot};

inline Enemy::Enemy(EnemyKind kind)
    : EnemyParamObjBase(&lbl_805EF6E8), EnemyStatusObjBase(&lbl_805EF6EC),
      EnemyDispObjBase(&lbl_80580F78), EnemyMoveObjBase(&lbl_805EF6F0),
      EnemyCtrlObjBase(&lbl_80580F88), EnemySetObjBase(&lbl_805EF6F4),
      m_charInfoId(static_cast<CharInfo::Id>(CharInfo::ID_GUN_SOLDIER + kind)), m_kind(kind),
      m_resourceKey(static_cast<ResourceKey>(RESOURCE_GUN_SOLDIER + kind)),
      m_creationFrame(g_gameState.clock.stageFrameCount), field_0x9C(0.0f, 0.0f, 0.0f) {
    m_registrationId = EnemyManager::Instance()->Register(this);
    m_charInfo = CreateEnemyCharInfo(m_charInfoId);
    m_charInfo->SetName(GetEnemyKindName(kind));
    m_weakCharInfo = m_charInfo;
    m_homePosition.Clear();
    m_homeRotation.Clear();
    field_0x54.Clear();
    m_destination.Clear();
    m_desiredRotation.Clear();
    m_rotatedForward.Clear();
    m_alpha = 0.0f;
    m_cameraTransparency = 1.0f;
    m_cameraTransparencyMask = 0;
    m_appearanceFrame = 0;
    m_lastVoiceFrame = 0;
}

/* Node 21 is armRu, the right upper arm in SOLDIERBK.BON (callback name inferred).
 * The search cylinder tests the nearest player's position, or the soldier's own
 * if there is no player.
 * While aiming and in range, turn towards the destination with pitch and yaw
 * limited to 30 and 10 degrees. Otherwise ease both angles back to zero. */
static void AimSoldierArm(_stMtnCallbackParam *data) {
    BkSoldierBase *soldier = static_cast<BkSoldierBase *>(data->argument);
    Matrix34 node;
    MotionMatrixToMatrix34(&node, data->matrix);
    Vector3 position(GetTranslation(&node));
    Angle2 angles;
    Matrix34 body = GetRotationMatrix(&soldier->GetRotation(), ROTATE_ORDER_XYZ);
    if (soldier->m_aimArm && soldier->IsTargetInBoundary()) {
        SetTranslation(&body, position);
        Vector3 local(body.Inverse() * soldier->GetDestination());
        Vector3 direction(local.Normalized());
        angles = ForwardToAngles(direction);
        float limit = 30.0f * (g_pi / 180.0f);
        if (angles.x > limit) {
            angles.x = limit;
        } else if (angles.x < -limit) {
            angles.x = -limit;
        }
        limit = 10.0f * (g_pi / 180.0f);
        if (angles.y > limit) {
            angles.y = limit;
        } else if (angles.y < -limit) {
            angles.y = -limit;
        }
    }
    soldier->m_armAngles.x =
        LerpAngle(soldier->m_armAngles.x, angles.x, 0.1f * soldier->GetTimeScale());
    soldier->m_armAngles.y =
        LerpAngle(soldier->m_armAngles.y, angles.y, 0.1f * soldier->GetTimeScale());
    Matrix34 turn;
    turn.SetIdentity();
    turn.RotateY(soldier->m_armAngles.y + soldier->GetRotation().y);
    turn.RotateX(soldier->m_armAngles.x);
    turn *= body.Inverse();
    node = turn * node;
    SetTranslation(&node, position);
    Matrix34ToMotionMatrix(data->matrix, &node);
}
#include "Game/ResourceManager.h"
#include "Game/TaskManager.h"

BkSoldierBase::BkSoldierBase()
    : SoldierCommonBase(ENEMY_BK_SOLDIER), m_weapon(0), m_voiceTimer(RandomRange(8.0f, 12.0f)) {
    SetEnemy(this);
    SetMotionTable(&s_motionTable);
    m_grapple = GRAPPLE_A;
    //! @bug Display can test the damage and death motions before the first hit sets their
    //! direction. The arm callback can run before either attack state sets the aiming flag.
    //! Portable builds start with both flags clear.
#ifndef SHADOW_MATCHING
    m_hitFromFront = false;
    m_aimArm = 0;
#endif
    m_appearDelay = 0.0f;
    m_appearEffectPlayed = false;
    m_stickAttackRequested = false;
    m_armAngles.Clear();
}

BkSoldierBase::~BkSoldierBase() {
    if (!m_enemy->m_set->IsFinishRequested()) {
        DestroyVehicle();
    }
    if (!m_shield.expired()) {
        m_shield.lock()->Release();
        m_shield.reset();
    }
    if (m_weapon != 0) {
        delete m_weapon;
        m_weapon = 0;
    }
    if (m_render) {
        _stMtnPlayWork *motion = m_render->GetPlayWork();
        if (motion != 0) {
            stMtnSetNodeCallback(motion, 21, 0, 0);
        }
    }
}

/* The labels of the WeaponType, AppearType and wait type entries' values. */
static const char *s_weaponTypeLabels[9] = {
    "Weapon : NONE",       "Weapon : BLACK_SWORD",  "Weapon : LIGHT_SHOT",
    "Weapon : FLASH_SHOT", "Weapon : BLACK_BARREL", "Weapon : SPLITTER",
    "Weapon : VACUUM_POD", "Weapon : HEAVY_SHOT",   "Weapon : RING_SHOT",
};
static const char *s_appearTypeLabels[6] = {
    "AppearType : STAND",       "AppearType : LINEAR_MOVE", "AppearType : TRIANGLE_MOVE",
    "AppearType : RANDOM_MOVE", "AppearType : OFFSETPOS",   "AppearType : WARP",
};
static const char *s_waitTypeLabels[3] = {
    "WaitType : ATTACK",
    "WaitType : HIDE",
    "WaitType : KAMAE",
};
/* Buffer for the wait type and move speed labels. */
static char s_label[0x80];

ScoreId BkSoldierBase::GetScoreId() {
    return m_setData.haveShield != 0 ? SCORE_BK_SOLDIER_SHIELD : SCORE_BK_SOLDIER;
}

void BkSoldierBase::ResetFromSetData(SetAdapter *owner) {
    LoadSetData(owner);
    SetDisplayPose(GetPosition(), GetRotation());
    m_control->ResetCtrl();
}

void BkSoldierBase::LoadSetData(SetAdapter *owner) {
    TEnemySetBase::LoadSetData(owner);
    owner->GetParams(&m_setData, sizeof(m_setData));
    // Keep each parameter inside its table range.
    if (m_setData.haveShield < 0) {
        m_setData.haveShield = 0;
    }
    if (m_setData.haveShield > 1) {
        m_setData.haveShield = 1;
    }
    if (m_setData.weaponType < WEAPON_NONE) {
        m_setData.weaponType = WEAPON_NONE;
    }
    if (m_setData.weaponType > WEAPON_RING_SHOT) {
        m_setData.weaponType = WEAPON_RING_SHOT;
    }
    if (m_setData.appearType < APPEAR_STAND) {
        m_setData.appearType = APPEAR_STAND;
    }
    if (m_setData.appearType > APPEAR_WARP) {
        m_setData.appearType = APPEAR_WARP;
    }
    if (m_setData.pos0WaitSec < 0.0f) {
        m_setData.pos0WaitSec = 0.0f;
    }
    if (m_setData.pos0WaitSec > 65536.0f) {
        m_setData.pos0WaitSec = 65536.0f;
    }
    if (m_setData.pos0MoveSpeedRatio < 0.0f) {
        m_setData.pos0MoveSpeedRatio = 0.0f;
    }
    if (m_setData.pos0MoveSpeedRatio > 65536.0f) {
        m_setData.pos0MoveSpeedRatio = 65536.0f;
    }
    if (m_setData.pos0WaitType < WAIT_ATTACK) {
        m_setData.pos0WaitType = WAIT_ATTACK;
    }
    if (m_setData.pos0WaitType > WAIT_KAMAE) {
        m_setData.pos0WaitType = WAIT_KAMAE;
    }
    if (m_setData.pos1X < -65536.0f) {
        m_setData.pos1X = -65536.0f;
    }
    if (m_setData.pos1X > 65536.0f) {
        m_setData.pos1X = 65536.0f;
    }
    if (m_setData.pos1Z < -65536.0f) {
        m_setData.pos1Z = -65536.0f;
    }
    if (m_setData.pos1Z > 65536.0f) {
        m_setData.pos1Z = 65536.0f;
    }
    if (m_setData.pos1WaitSec < 0.0f) {
        m_setData.pos1WaitSec = 0.0f;
    }
    if (m_setData.pos1WaitSec > 65536.0f) {
        m_setData.pos1WaitSec = 65536.0f;
    }
    if (m_setData.pos1MoveSpeedRatio < 0.0f) {
        m_setData.pos1MoveSpeedRatio = 0.0f;
    }
    if (m_setData.pos1MoveSpeedRatio > 65536.0f) {
        m_setData.pos1MoveSpeedRatio = 65536.0f;
    }
    if (m_setData.pos1WaitType < WAIT_ATTACK) {
        m_setData.pos1WaitType = WAIT_ATTACK;
    }
    if (m_setData.pos1WaitType > WAIT_KAMAE) {
        m_setData.pos1WaitType = WAIT_KAMAE;
    }
    if (m_setData.pos2X < -65536.0f) {
        m_setData.pos2X = -65536.0f;
    }
    if (m_setData.pos2X > 65536.0f) {
        m_setData.pos2X = 65536.0f;
    }
    if (m_setData.pos2Z < -65536.0f) {
        m_setData.pos2Z = -65536.0f;
    }
    if (m_setData.pos2Z > 65536.0f) {
        m_setData.pos2Z = 65536.0f;
    }
    if (m_setData.pos2WaitSec < 0.0f) {
        m_setData.pos2WaitSec = 0.0f;
    }
    if (m_setData.pos2WaitSec > 65536.0f) {
        m_setData.pos2WaitSec = 65536.0f;
    }
    if (m_setData.pos2MoveSpeedRatio < 0.0f) {
        m_setData.pos2MoveSpeedRatio = 0.0f;
    }
    if (m_setData.pos2MoveSpeedRatio > 65536.0f) {
        m_setData.pos2MoveSpeedRatio = 65536.0f;
    }
    if (m_setData.pos2WaitType < WAIT_ATTACK) {
        m_setData.pos2WaitType = WAIT_ATTACK;
    }
    if (m_setData.pos2WaitType > WAIT_KAMAE) {
        m_setData.pos2WaitType = WAIT_KAMAE;
    }
    SetupWaitPoints(m_setData, m_enemy->GetHomePosition());
    if (m_appearType == APPEAR_OFFSET || m_appearType == APPEAR_WARP) {
        GetPosition().x += m_setData.pos1X;
        GetPosition().y += m_setData.pos1WaitSec;
        GetPosition().z += m_setData.pos1Z;
    }
    if (m_appearType == APPEAR_WARP) {
        m_appearDelay = 1.0f;
    }
}

void BkSoldierBase::CheckAppearance() {
    if (m_appearType == APPEAR_OFFSET || m_appearType == APPEAR_WARP) {
        if (!m_enemy->IsInBoundary(m_control->GetTargetPosition())) {
            m_enemy->m_status->SetAppeared(false);
            m_enemy->m_status->SetHidden(true);
            if (m_weapon != 0) {
                m_weapon->Hide();
            }
            return;
        }
        if ((m_appearDelay -= GetDeltaTime()) >= 0.0f) {
            if (!m_appearEffectPlayed) {
                m_appearEffectPlayed = true;
                PlayAppearEffect();
            }
            m_enemy->m_status->SetAppeared(false);
            m_enemy->m_status->SetHidden(true);
            return;
        }
    }
    if (m_weapon != 0) {
        m_weapon->Show();
    }
    m_enemy->m_status->SetHidden(false);
    m_enemy->m_status->SetAppeared(true);
}

void BkSoldierBase::CreateRender() {
    ResourceManager *resources = ResourceManager::Instance();
    int key = m_resourceKey;
    unsigned int boneId = resources->GetBoneId(key, 6);
    u32 motionId = resources->GetMotionId(key, 8);
    m_render = EnemyRender::Create(key, EnemyModelDesc(s_soldierParts, 1), boneId, motionId);
    _stMtnPlayWork *motion = m_render->GetPlayWork();
    if (motion != 0) {
        stMtnSetNodeCallback(motion, 21, AimSoldierArm, this);
    }
}

boost::weak_ptr<EnemyShield> BkSoldierBase::CreateShield() {
    boost::weak_ptr<EnemyShield> shield =
        EnemyShield::Create(this, EnemyModelDesc(s_soldierShieldParts, 2), 0x1C);
    return shield;
}

void BkSoldierBase::SetupDisplay() {
    EnemyDispCommon::SetupDisplay();
    if (m_shield.expired() && m_hasShield) {
        m_shield = CreateShield();
    }
    if (m_weapon == 0 && GetWeaponType() != WEAPON_NONE) {
        m_weapon = new EnemyWeapon(boost::weak_ptr<CharInfo>(GetCharInfo()),
                                   s_weaponKinds[GetWeaponType()]);
    }
    if (m_vehicle.expired() && m_setData.rideAirSaucer != 0 &&
        Vehicle::IsAvailable(Vehicle::Kind::AirSaucer)) {
        Vehicle::VehicleTask *task = Vehicle::CreateVehicle(Vehicle::Kind::AirSaucer);
        if (task != 0) {
            task->SetRemovalRange(m_enemy->m_set->GetSetAdapter()->GetRangeWithMargin());
            task->SetTransform(&m_enemy->GetPosition(), &m_enemy->GetRotation());
            m_vehicle = task->GetVehicle();
            boost::shared_ptr<Vehicle::TVehicleBase> vehicle = m_vehicle.lock();
            if (vehicle) {
                vehicle->SetDriver(boost::weak_ptr<CharInfo>(GetCharInfo()));
            }
        }
    }
}

void BkSoldierBase::UpdateDisplay(float dt) {
    EnemyWalkerCommon::UpdateDisplay(dt);
    if (!m_shield.expired()) {
        if (m_shield.lock()->IsDetached()) {
            m_shield.reset();
            m_hasShield = false;
        }
    } else if (IsDamaged() && !WasDamaged()) {
        PlayVoice(SE_EN021_BKVOICE3);
    }
    if (m_weapon != 0) {
        if (m_weapon->IsStick()) {
            if (m_stickAttackRequested) {
                if (!m_weapon->IsStickAttacking()) {
                    StartWeaponAttack();
                }
            } else if (m_weapon->IsStickAttacking()) {
                EndWeaponAttack();
            }
        }
        m_stickAttackRequested = false;
        Matrix34 *frame = m_enemy->m_display->GetMotion()->GetNodeMatrix(0x18);
        m_weapon->SetInvertedMountPose(frame);
        m_weapon->SetAlpha(GetAlpha());
        m_weapon->Update(dt);
    }
    if (m_enemy->IsInBoundary(m_enemy->m_control->GetTargetPosition())) {
        float timer = m_voiceTimer - dt;
        m_voiceTimer = timer;
        if (timer < 0.0f) {
            m_voiceTimer = RandomRange(8.0f, 12.0f);
            static bool alternate = false;
            alternate ^= true;
            PlayVoice(alternate ? static_cast<u16>(SE_EN019_BKVOICE1)
                                : static_cast<u16>(SE_EN020_BKVOICE2));
        }
    }
}

void BkSoldierBase::OnMotionEvent(EnemyMotionEventArg &event) {
    EnemyDispCommon::OnMotionEvent(event);
    EnemyWeapon *weapon = m_weapon;
    if (weapon != 0 && event.eventId == EnemyMotionEventArg::MOTION_ATTRIBUTE) {
        if (static_cast<const EnemyMotionAttribute *>(event.payload)->kind ==
            EnemyMotionAttribute::ATTACK) {
            weapon->m_aimAtPlayer = false;
            weapon->Shoot();
        }
    } else if (weapon != 0 && event.eventId == EnemyMotionEventArg::ATTACK_WINDOW) {
        if (static_cast<const EnemyAttackWindow *>(event.payload)->id == 0) {
            m_stickAttackRequested = true;
        }
    }
}

bool BkSoldierBase::OnDisplayEvent(EnemyDisplayEvent *event) {
    if (EnemyDispCommon::OnDisplayEvent(event)) {
        return true;
    }
    switch (event->id) {
    case EnemyDisplayEvent::BK_FOOTSTEP:
        PlaySound(SE_EN017_BKFOOTSTEP);
        PlayFootstepEffect();
        break;
    case EnemyDisplayEvent::BK_LANDING:
        Vibration::StartWithPos(10, &GetPosition(), Vibration::PAD_ALL);
        PlaySound(SE_EN016_BKLANDING);
        break;
    case EnemyDisplayEvent::BK_SWORD_SWISH:
        PlaySound(SE_WV05_SWISH1);
        break;
    }
    return true;
}

int BkSoldierBase::GetWaitMotion() const {
    return GetCautionMotion();
}

int BkSoldierBase::GetMoveMotion() {
    if (m_setData.rideAirSaucer) {
        return GetWaitMotion();
    }
    switch (GetWeaponType()) {
    case WEAPON_NONE:
    case WEAPON_BLACK_SWORD:
        return MOTION_MOVE;
    default:
        return m_hasShield ? MOTION_MOVE_SHIELD : MOTION_MOVE_GUN;
    }
}

int BkSoldierBase::GetFallMotion() {
    return MOTION_FALL;
}

int BkSoldierBase::GetCautionMotion() const {
    switch (GetWeaponType()) {
    case WEAPON_NONE:
    case WEAPON_BLACK_SWORD:
        return MOTION_WAIT;
    default:
        return m_hasShield ? MOTION_WAIT_SHIELD : MOTION_WAIT_GUN;
    }
}

int BkSoldierBase::GetAttackMotion() {
    switch (GetWeaponType()) {
    case WEAPON_NONE:
        return m_grapple == GRAPPLE_A ? MOTION_GRAPPLE_A : MOTION_GRAPPLE_B;
    case WEAPON_BLACK_SWORD:
        return MOTION_SWORD_ATTACK;
    default:
        return MOTION_GUN_ATTACK;
    }
}

int BkSoldierBase::GetDamageMotion() const {
    return m_hitFromFront ? MOTION_DAMAGE_FRONT : MOTION_DAMAGE_BACK;
}

int BkSoldierBase::GetDeadMotion() const {
    return m_hitFromFront ? MOTION_DEAD_FRONT : MOTION_DEAD_BACK;
}

int BkSoldierBase::GetGuardMotion() {
    return MOTION_GUARD;
}

int BkSoldierBase::GetWaitActMotion(WaitActPointIndex index) {
    int result = MOTION_WAIT;
    switch (m_waitPoints[index].waitType) {
    case WAIT_ATTACK:
        if (GetWeaponType() != WEAPON_NONE) {
            result = m_enemy->m_parameter->GetAttackMotion();
        } else {
            result = GetWaitMotion();
        }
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

WaitActMoveType BkSoldierBase::GetWaitActMoveType() {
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
    case APPEAR_WARP:
        break;
    }
    return result;
}

void BkSoldierBase::OnDamage(AttackCallbackParam *param) {
    boost::shared_ptr<CharaColliAttack> attack(param->m_attacker);
    if (!m_shield.expired() && attack) {
        if (attack->m_kindFlags & ATTACK_KIND_BULLET) {
            if (std::fabs(m_enemy->GetYawDifference(param->m_direction)) < 0.5f * g_pi) {
                param->m_result = ATTACK_RESULT_BLOCKED;
                GetStatusFlags()->Set(BIT_GUARD_REQUESTED);
                PlaySound(SE_EN118_BKSHIELD1);
                return;
            }
        }
        if (!(attack->m_kindFlags & ATTACK_KIND_DASH)) {
            m_shield.lock()->AbsorbDamage(param);
            param->m_result = ATTACK_RESULT_DAMAGED;
            if (m_shield.lock()->IsDetached()) {
                PlaySound(SE_EN119_BKSHILED2);
                m_knockbackPending = true;
                m_shield.reset();
                m_hasShield = false;
            } else {
                PlaySound(SE_EN118_BKSHIELD1);
                GetStatusFlags()->Set(BIT_GUARD_REQUESTED);
            }
        }
        EnemyStatusCommon::OnDamage(param);
    } else {
        EnemyStatusCommon::OnDamage(param);
    }
    if (m_enemy->m_status->GetDamageDirection() == DAMAGE_FRONT) {
        m_hitFromFront = true;
    } else {
        m_hitFromFront = false;
    }
}

void BkSoldierBase::PlayAppearEffect() {
    EnemyDispCommon::PlayAppearEffect();
    AudioManager::Instance()->Play(SE_EN018_BKWARP, &GetPosition(), 0, SE_OPTION_POSITION);
}

void BkSoldierBase::StartWeaponAttack() {
    if (m_weapon != 0) {
        if (m_weapon->IsStick()) {
            m_weapon->StartStickAttack();
        } else if (m_weapon->IsVacuum()) {
            m_weapon->StartVacuum();
        }
    }
}

void BkSoldierBase::EndWeaponAttack() {
    if (m_weapon != 0) {
        if (m_weapon->IsStick()) {
            m_weapon->EndStickAttack();
        } else if (m_weapon->IsVacuum()) {
            m_weapon->StopVacuum();
        }
    }
}

void BkSoldierBase::DestroyVehicle() {
    if (boost::shared_ptr<Vehicle::TVehicleBase> vehicle = m_vehicle.lock()) {
        vehicle->Finish();
        m_vehicle.reset();
    }
}

void BkSoldierBase::LeaveVehicle() {
    m_setData.rideAirSaucer = 0;
    if (boost::shared_ptr<Vehicle::TVehicleBase> vehicle = m_vehicle.lock()) {
        vehicle->StopDriving();
        vehicle->ReleaseDriver(boost::weak_ptr<CharInfo>(GetCharInfo()));
        m_vehicle.reset();
        GetRotation().x = 0.0f;
        GetRotation().z = 0.0f;
    }
}

bool BkSoldierBase::IsTargetInBoundary() {
    if (IsInBoundary(m_control->GetTargetPosition())) {
        return true;
    }
    return false;
}

void BkSoldierBase::OnDeath() {
    EnemyStatusCommon::OnDeath();
    PlayVoice(SE_EN022_BKVOICE4);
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

void BkSoldierBase::OnKnockback() {
    if (!m_vehicle.expired()) {
        LeaveVehicle();
    }
}

void BkSoldierBase::UpdateMovement(float dt) {
    if (m_setData.rideAirSaucer != 0) {
        if (boost::shared_ptr<Vehicle::TVehicleBase> vehicle = m_vehicle.lock()) {
            Vector3 toTarget = GetDestination() - GetPosition();
            vehicle->m_rotation.y = GetRotation().y;
            vehicle->ReceiveCommand(new AccelerateInputCommand(toTarget.Normalized(), 4));
            vehicle->GetSeatTransform(&GetPosition(), &GetRotation());
            return;
        }
    }
    EnemyMoveCommon::UpdateMovement(dt);
}

/* Label callback for WeaponType through Pos2_MoveSpeedRatio (name inferred). AppearType sets
 * the mode for later entries. STAND uses Stnd_ for the wait type. LINEAR_MOVE labels positions
 * 0 and 1, TRIANGLE_MOVE all three. RANDOM_MOVE uses Rand_ for position 0 and Pos1_WaitSec for
 * RandomMoveRange. OFFSETPOS and WARP label Pos1_WaitSec as Pos1_Y, the vertical offset.
 * Entries the mode does not use get an empty label. */
const char *GetBkSoldierParamLabel(GadgetParamCursor *cursor) {
    static int s_appearType = BkSoldierBase::APPEAR_STAND;

    //! @bug The original passes an integer to %f. Portable builds use the float field for these
    //! PARAM_SINGLE entries. Bind a reference so other entries never read the speed ratio.
#ifdef SHADOW_MATCHING
    const s32 &moveSpeedRatio = cursor->m_value;
#else
    const float &moveSpeedRatio = cursor->m_floatValue;
#endif

    switch (cursor->m_index) {
    case 8:
        return s_weaponTypeLabels[cursor->m_value];
    case 9:
        s_appearType = cursor->m_value;
        return s_appearTypeLabels[cursor->m_value];
    case 10:
        if (s_appearType == BkSoldierBase::APPEAR_RANDOM_MOVE) {
            sprintf(s_label, "Rand_%s", s_waitTypeLabels[cursor->m_value]);
        } else if (s_appearType == BkSoldierBase::APPEAR_LINEAR_MOVE ||
                   s_appearType == BkSoldierBase::APPEAR_TRIANGLE_MOVE) {
            sprintf(s_label, "Pos0_%s", s_waitTypeLabels[cursor->m_value]);
        } else {
            sprintf(s_label, "Stnd_%s", s_waitTypeLabels[cursor->m_value]);
        }
        return s_label;
    case 11:
        if (s_appearType == BkSoldierBase::APPEAR_LINEAR_MOVE ||
            s_appearType == BkSoldierBase::APPEAR_TRIANGLE_MOVE ||
            s_appearType == BkSoldierBase::APPEAR_RANDOM_MOVE) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 12:
        if (s_appearType == BkSoldierBase::APPEAR_RANDOM_MOVE) {
            sprintf(s_label, "Rand_MoveSpeedRatio %f", moveSpeedRatio);
            return s_label;
        }
        if (s_appearType == BkSoldierBase::APPEAR_LINEAR_MOVE ||
            s_appearType == BkSoldierBase::APPEAR_TRIANGLE_MOVE) {
            sprintf(s_label, "Pos0_MoveSpeedRatio %f", moveSpeedRatio);
            return s_label;
        }
        break;
    case 13:
    case 14:
        if (s_appearType == BkSoldierBase::APPEAR_LINEAR_MOVE ||
            s_appearType == BkSoldierBase::APPEAR_TRIANGLE_MOVE ||
            s_appearType == BkSoldierBase::APPEAR_OFFSET ||
            s_appearType == BkSoldierBase::APPEAR_WARP) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 15:
        if (s_appearType == BkSoldierBase::APPEAR_LINEAR_MOVE ||
            s_appearType == BkSoldierBase::APPEAR_TRIANGLE_MOVE) {
            sprintf(s_label, "Pos1_%s", s_waitTypeLabels[cursor->m_value]);
            return s_label;
        }
        break;
    case 16:
        if (s_appearType == BkSoldierBase::APPEAR_RANDOM_MOVE) {
            return "RandomMoveRange";
        }
        if (s_appearType == BkSoldierBase::APPEAR_OFFSET ||
            s_appearType == BkSoldierBase::APPEAR_WARP) {
            return "Pos1_Y";
        }
        if (s_appearType == BkSoldierBase::APPEAR_LINEAR_MOVE ||
            s_appearType == BkSoldierBase::APPEAR_TRIANGLE_MOVE) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 17:
        if (s_appearType == BkSoldierBase::APPEAR_LINEAR_MOVE ||
            s_appearType == BkSoldierBase::APPEAR_TRIANGLE_MOVE) {
            sprintf(s_label, "Pos1_MoveSpeedRatio %f", moveSpeedRatio);
            return s_label;
        }
        break;
    case 18:
    case 19:
    case 21:
        if (s_appearType == BkSoldierBase::APPEAR_TRIANGLE_MOVE) {
            return cursor->m_params[cursor->m_index].name;
        }
        break;
    case 22:
        if (s_appearType == BkSoldierBase::APPEAR_TRIANGLE_MOVE) {
            sprintf(s_label, "Pos2_MoveSpeedRatio %f", moveSpeedRatio);
            return s_label;
        }
        break;
    case 20:
        if (s_appearType == BkSoldierBase::APPEAR_TRIANGLE_MOVE) {
            sprintf(s_label, "Pos2_%s", s_waitTypeLabels[cursor->m_value]);
            return s_label;
        }
        break;
    }
    return "";
}

BkSoldier::BkSoldier(Task *parent, SetAdapter *owner)
    : EnemyTemplate<BkSoldierBase, BkSoldierAI>(parent, owner) {
    SetEnemy(this);
    m_name = s_name;
}

BkSoldier::~BkSoldier() {}

void BkSoldier::Initialize() {
    ResourceManager *resources = ResourceManager::Instance();
    resources->Register(RESOURCE_BK_SOLDIER, new ResourceOneFile("enemy/BkSoldierData.one", false));
}

void BkSoldier::Finalize() {
    ResourceManager::Instance()->Remove(RESOURCE_BK_SOLDIER);
}

void BkSoldier::Create(SetAdapter *owner) {
    new BkSoldier(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy), owner);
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
    {PARAM_SINT32, "WeaponType", 0, 0, 8, 0.0f, 0.0f, 0.0f, GetBkSoldierParamLabel, 0},
    {PARAM_SINT32, "AppearType", 0, 0, 5, 0.0f, 0.0f, 0.0f, GetBkSoldierParamLabel, 0},
    {PARAM_SINT32, "Pos0_WaitType", 0, 0, 2, 0.0f, 0.0f, 0.0f, GetBkSoldierParamLabel, 0},
    {PARAM_SINGLE, "Pos0_WaitSec", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetBkSoldierParamLabel, 0},
    {PARAM_SINGLE, "Pos0_MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetBkSoldierParamLabel, 0},
    {PARAM_SINGLE, "Pos1_X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetBkSoldierParamLabel, 0},
    {PARAM_SINGLE, "Pos1_Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetBkSoldierParamLabel, 0},
    {PARAM_SINT32, "Pos1_WaitType", 0, 0, 2, 0.0f, 0.0f, 0.0f, GetBkSoldierParamLabel, 0},
    {PARAM_SINGLE, "Pos1_WaitSec", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetBkSoldierParamLabel, 0},
    {PARAM_SINGLE, "Pos1_MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetBkSoldierParamLabel, 0},
    {PARAM_SINGLE, "Pos2_X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetBkSoldierParamLabel, 0},
    {PARAM_SINGLE, "Pos2_Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetBkSoldierParamLabel, 0},
    {PARAM_SINT32, "Pos2_WaitType", 0, 0, 2, 0.0f, 0.0f, 0.0f, GetBkSoldierParamLabel, 0},
    {PARAM_SINGLE, "Pos2_WaitSec", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetBkSoldierParamLabel, 0},
    {PARAM_SINGLE, "Pos2_MoveSpeedRatio", 0, 0, 0, 1.0f, 0.0f, 65536.0f, GetBkSoldierParamLabel, 0},
    {PARAM_SINT32, "RideAirSaucer", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_END},
};

/* Descriptor for the "BK_SOLDIER" gadget type (name inferred). */
GadgetTypeInfo g_bkSoldierGadgetTypeInfo = {
    "BK_SOLDIER",
    BkSoldier::Initialize,
    BkSoldier::Finalize,
    BkSoldier::Create,
    0,
    0,
    0x8D,
    2,
    0,
    5,
    s_paramInfo,
};

const char *BkSoldier::s_name = "BkSoldier";
