#ifndef GAME_BOSS_BLACKBULL_BLACKBULL0412CTRLUNIT_H
#define GAME_BOSS_BLACKBULL_BLACKBULL0412CTRLUNIT_H

#include "Game/Boss/BossCtrlUnit.h"
#include "Game/Boss/BossVarParam.h"
#include "Game/Math/Geometry.h"
#include <dolphin/types.h>
#include "layout_check.h"

struct EnemyMotionAttribute;

/* The settings of both Black Bull bosses at 0x74 of BlackBullVarParam (struct and member names
 * inferred from their uses across the Black Bull units). In the PS2 release (SLUS-21261) the record
 * has a constructor of its own (0x4FBC00). BlackBull0210::Init sets fireExplosionRadius =
 * fireBallRadius and knockOffDeflectAngle = 45.0f; BlackBull0412::Init sets knockOffDeflectAngle =
 * 0.0f and fireBallMaxDistance = fireWaveMaxRadius = 500.0f. */
struct BlackBullParams {
    BlackBullParams() {
        moveSpring = 0.55f;
        moveDrag = 1.2f;
        arrivalDistance = 20.0f;
        turnSpring = 1.5f;
        turnDrag = 1.5f;
        turnMotionAngle = 10.0f;
        waitTime = 5.0f;
        hitInvincibleTime = 0.5f;
        heroGaugePerDamage = 500;
        maxComboHits = 3;
        eyeTrackBlendRate = 3.0f;
        neckTrackBlendRate = 2.0f;
        knockOffSpeed = 200.0f;
        knockOffDecel = 10.0f;
        knockOffDeflectAngle = 0.0f;
        closeRangeDistance = 80.0f;
        fireWaveSpeed = 300.0f;
        fireWaveMaxRadius = 200.0f;
        fireWaveHalfHeight = 15.0f;
        fireWaveThickness = 40.0f;
        waveringShotCount = 3;
        waveringBlendFrames = 80.0f;
        fireBallRadius = 20.0f;
        fireBallSpeed = 180.0f;
        fireBallMaxDistance = 700.0f;
        fireExplosionRadius = 50.0f;
        targetFollowSpeed = 280.0f;
        turnHardAngle = 30.0f;
        shadowSize = 40.0f;
        maxComboDamage = 10.0f;
        dizzyDuration = 5.0f;
        dizzyDropHeight = 30.0f;
        cameraMinDistance = 100.0f;
        cameraMaxDistance = 500.0f;
    }

    /* Damped-spring stiffness and velocity damping toward m_goalPosition in Move::Update. */
    /* 0x00 */ float moveSpring;
    /* 0x04 */ float moveDrag;
    /* Threshold on m_goalDistance to finish CHASE/ESCAPE, and on incoming m_goalDistance to pick
     * velocity yaw in Move::Update while !m_moveStopped and m_faceVelocity is set. */
    /* 0x08 */ float arrivalDistance;
    /* Damped-spring stiffness and angular damping for yaw turning in Move::Update. */
    /* 0x0C */ float turnSpring;
    /* 0x10 */ float turnDrag;
    /* Yaw-error threshold (degrees) for MoveMotion turn checks and 0210 WAIT facing. */
    /* 0x14 */ float turnMotionAngle;
    /* Initial WAIT timer (seconds) when m_skipWaitDelay is clear (0210 ATK_CLOSERANGE bypasses
     * it). */
    /* 0x18 */ float waitTime;
    /* Elapsed-time threshold in GET_ATK (seconds) to clear m_damageDisabled while 0210 combo damage
     * is at or below the limit or 0412 hit count is below it. */
    /* 0x1C */ float hitInvincibleTime;
    /* Hero gauge points added per unit of eye damage in AttackCallbackEye::OnDamage. */
    /* 0x20 */ int heroGaugePerDamage;
    /* Homing-attack combo hit threshold for voice playback, DIZZY (0210), and ESCAPE (signedness
     * inferred). */
    /* 0x24 */ s32 maxComboHits;
    /* Blend-weight rate per second for AdjustEye and AdjustNeck. */
    /* 0x28 */ float eyeTrackBlendRate;
    /* 0x2C */ float neckTrackBlendRate;
    /* Initial homing-attack knockback speed, per-update speed loss, and max Y deflection (degrees)
     * away from the chosen arena axis in KnockOff (near a diagonal, the push chooses the axis). */
    /* 0x30 */ float knockOffSpeed;
    /* 0x34 */ float knockOffDecel;
    /* 0x38 */ float knockOffDeflectAngle;
    /* Horizontal m_targetDistance threshold for ATK_CLOSERANGE and 0412 FixLookCharCamera. */
    /* 0x3C */ float closeRangeDistance;
    /* WaveRingFire expansion speed (divided by 120 for scale/sec) and WallFire travel speed. */
    /* 0x40 */ float fireWaveSpeed;
    /* WaveRingFire ending radius; WallFire spawns at +/- (fireWaveMaxRadius - 60) on X/Z. */
    /* 0x44 */ float fireWaveMaxRadius;
    /* Vertical half-thickness and radial/front-to-back thickness of WaveRingFire and WallFire. */
    /* 0x48 */ float fireWaveHalfHeight;
    /* 0x4C */ float fireWaveThickness;
    /* Number of shots/rings and restart blend/rewind frames in ATK_WAVERING (waveringShotCount
     * signedness inferred). */
    /* 0x50 */ s32 waveringShotCount;
    /* 0x54 */ float waveringBlendFrames;
    /* FireBall sphere radius, launch speed, max travel distance, and FireExplosion max radius. */
    /* 0x58 */ float fireBallRadius;
    /* 0x5C */ float fireBallSpeed;
    /* 0x60 */ float fireBallMaxDistance;
    /* 0x64 */ float fireExplosionRadius;
    /* Maximum speed at which m_targetPosition follows m_playerPosition in GetStatus::Update. */
    /* 0x68 */ float targetFollowSpeed;
    /* Yaw-error threshold (degrees) selecting left/right turn motions in MoveMotion. */
    /* 0x6C */ float turnHardAngle;
    /* Radius passed to BossCtrlUnit_Shadow in BlackBull0210::Init and BlackBull0412::Init. */
    /* 0x70 */ float shadowSize;
    /* Eye damage threshold in 0210 GET_ATK, GET_COMBO, WAIT, and Dizzy::Update. */
    /* 0x74 */ float maxComboDamage;
    /* Base duration (seconds) and drop height used to compute BlackBullCtrlUnit_Dizzy's vertical
     * rate (dizzyDropHeight / dizzyDuration); each Update applies the full step before ending on
     * negative time or m_comboDamage > maxComboDamage. */
    /* 0x78 */ float dizzyDuration;
    /* 0x7C */ float dizzyDropHeight;
    /* Horizontal m_targetDistance bounds for BlackBull0210CtrlUnit_FixLookCharCamera (min applies
     * only while m_playerPosition.y < boss.y). */
    /* 0x80 */ float cameraMinDistance;
    /* 0x84 */ float cameraMaxDistance;
};
CHECK_SIZEOF(BlackBullParams, 0x88);

/* BlackBullVarParam (class name from RTTI, base BossVarParam): shared variables of the Black Bull
 * bosses. Member names other than placeholders are inferred from their uses across the Black Bull
 * units and shared boss VarParam conventions. */
struct BlackBullVarParam : public BossVarParam {
    BlackBullVarParam() {
        m_charInfo = boost::shared_ptr<BossCharInfo>(new BossCharInfo(CharInfo::ID_BLACK_BULL));
        m_neckPitchOffset = -31.0f;
        m_eyeTrackEnabled = 1;
        m_neckTrackEnabled = 1;
        m_playerGrinding = 0;
        m_playerOnGround = 0;
        m_moveStopped = 0;
        m_turnStopped = 0;
        m_targetLocked = 0;
        m_faceVelocity = 1;
        m_skipWaitDelay = 0;
        m_dizzyFinished = 0;
        m_dizzyActive = 0;
        m_comboHits = 0;
        m_comboDamage = 0.0f;
        m_weaponDamage = 0.0f;
        m_activeEventId = -1;
        m_motionAttribute = 0;
    }
    virtual ~BlackBullVarParam() {}

    /* 0x074 */ BlackBullParams m_params;
    /* Destination point approached by Move::Update. */
    /* 0x0FC */ Vector3 m_goalPosition;
    /* Starting position copied from m_charInfo->m_position in BlackBull0210/0412::Init. */
    /* 0x108 */ Vector3 m_homePosition;
    /* Distance from boss to m_goalPosition updated after the movement step in Move::Update. */
    /* 0x114 */ float m_goalDistance;
    /* Wrapped difference yaw - m_charInfo->m_rotation.y in [-pi, pi] from Move::Update. */
    /* 0x118 */ float m_remainingTurn;
    /* Boss polar angle around the origin (atan2(-x, -z), radians) from GetStatus::Update. */
    /* 0x11C */ float m_orbitAngle;
    /* Nonzero disables linear spring movement in Move::Update and zeroes m_velocity. */
    /* 0x120 */ u8 m_moveStopped;
    /* Nonzero disables angular spring turning in Move::Update and zeroes m_turnSpeed. */
    /* 0x121 */ u8 m_turnStopped;
    /* Nonzero stops GetStatus::Update from overwriting m_targetPosition with the player. */
    /* 0x122 */ u8 m_targetLocked;
    /* While !m_moveStopped and incoming m_goalDistance > arrivalDistance, Move::Update selects
     * velocity yaw as its target heading (turning still depends on !m_turnStopped). */
    /* 0x123 */ u8 m_faceVelocity;
    /* Set while BlackBullCtrlUnit_Dizzy is running; cleared when 0210 DIZZY leaves for ESCAPE. */
    /* 0x124 */ u8 m_dizzyActive;
    /* Set by BlackBullCtrlUnit_Dizzy when its timer expires or m_comboDamage exceeds limit. */
    /* 0x125 */ u8 m_dizzyFinished;
    /* 0x126 */ u8 field_0x126[0x128 - 0x126];
    /* Linear velocity integrated by Move::Update (y also seeded by 0412 ESCAPE). */
    /* 0x128 */ Vector3 m_velocity;
    /* Angular yaw velocity (rad/sec) integrated by Move::Update. */
    /* 0x134 */ float m_turnSpeed;
    /* Rate-limited target position following m_playerPosition at m_params.targetFollowSpeed. */
    /* 0x138 */ Vector3 m_targetPosition;
    /* Previous update's m_targetPosition used to clamp step length in GetStatus::Update. */
    /* 0x144 */ Vector3 m_previousTargetPosition;
    /* Unsmoothed player position copied in GetStatus::Update. */
    /* 0x150 */ Vector3 m_playerPosition;
    /* Horizontal XZ distance from boss to m_targetPosition computed in GetStatus::Update. */
    /* 0x15C */ float m_targetDistance;
    /* Polar angle of m_targetPosition around the origin (radians) from GetStatus::Update. */
    /* 0x160 */ float m_targetOrbitAngle;
    /* Yaw angle from boss to m_targetPosition (radians) from GetStatus::Update. */
    /* 0x164 */ float m_targetAngle;
    /* Nonzero while IsPlayerGrinding / IsPlayerOnGround returned true in GetStatus::Update. */
    /* 0x168 */ u8 m_playerGrinding;
    /* 0x169 */ u8 m_playerOnGround;
    /* 0x16A */ u8 field_0x16A[0x16C - 0x16A];
    /* Fixed pitch offset (-31.0f degrees) applied around AdjustNeck's LookAt turn. */
    /* 0x16C */ float m_neckPitchOffset;
    /* Nonzero blends AdjustEye / AdjustNeck toward full tracking weight; 0 blends back to 0. */
    /* 0x170 */ u8 m_eyeTrackEnabled;
    /* 0x171 */ u8 m_neckTrackEnabled;
    /* When nonzero, WAIT starts with 0 delay instead of m_params.waitTime, then clears it. */
    /* 0x172 */ u8 m_skipWaitDelay;
    /* 0x173 */ u8 field_0x173; // not accessed by the decompiled code
    /* Eye damage accumulated since 0210 ESCAPE cleared it (compared against
     * m_params.maxComboDamage). */
    /* 0x174 */ float m_comboDamage;
    /* Weapon eye damage accumulated since 0210 ESCAPE cleared it (0210 WAIT escapes if > 0). */
    /* 0x178 */ float m_weaponDamage;
    /* Homing-attack hit count incremented in GET_ATK and cleared by WAIT, GET_COMBO, and 0210 DIZZY
     * (signedness inferred). */
    /* 0x17C */ s32 m_comboHits;
    /* Active SetControl event ID woken by 0210 WAIT (-1 when none; signedness inferred). */
    /* 0x180 */ s32 m_activeEventId;
    /* The payload of MOTION_EVENT_ATTRIBUTE (see BlackBullCtrlUnit_CheckMotionAttribute). */
    /* 0x184 */ const EnemyMotionAttribute *m_motionAttribute;
};
CHECK_SIZEOF(BlackBullVarParam, 0x188);
CHECK_OFFSETOF(BlackBullVarParam, m_remainingTurn, 0x118);
CHECK_OFFSETOF(BlackBullVarParam, m_moveStopped, 0x120);
CHECK_OFFSETOF(BlackBullVarParam, m_turnStopped, 0x121);
CHECK_OFFSETOF(BlackBullVarParam, m_playerPosition, 0x150);
CHECK_OFFSETOF(BlackBullVarParam, m_targetDistance, 0x15C);

/* The BlackBull0412 boss's own tuning values, set by its constructor (USA (GUPE8P) 0x80243BC4).
 * Struct and member names are inferred from their uses across the BlackBull0412 units. */
struct BlackBull0412Params {
    BlackBull0412Params()
        : waveringDropStep(40.0f), waveringStartHeight(95.0f), escapeAccel(1000.0f),
          escapeHeight(20.0f), chargeColliOffset0(-6.0f, 2.0f, 0.0f),
          chargeColliOffset1(6.0f, 2.0f, 0.0f), chargeColliRadius(15.0f) {}

    /* Vertical drop per fire ring over ATK_WAVERING's restart blend, and initial height target over
     * 1.25 seconds at ATK_WAVERING start. */
    /* 0x00 */ float waveringDropStep;
    /* 0x04 */ float waveringStartHeight;
    /* Upward acceleration in 0412 ESCAPE and Y height that ends the upward climb phase. */
    /* 0x08 */ float escapeAccel;
    /* 0x0C */ float escapeHeight;
    /* Local offsets of ATK_CHARGE's two attacking collision objects in nodes 0x139D and 0x139F. */
    /* 0x10 */ Vector3 chargeColliOffset0;
    /* 0x1C */ Vector3 chargeColliOffset1;
    /* Radius of ATK_CHARGE's two attacking collision spheres. */
    /* 0x28 */ float chargeColliRadius;
};
CHECK_SIZEOF(BlackBull0412Params, 0x2C);

struct BlackBull0412VarParam : public BlackBullVarParam {
    BlackBull0412VarParam() {}
    virtual ~BlackBull0412VarParam() {}

    /* 0x188 */ BlackBull0412Params m_stageParams; /* name inferred */
};
/* Embedded in BlackBull0412, where Task's 8-byte alignment adds 4 bytes of tail padding on
 * GameCube (nothing accesses the 4 bytes after m_stageParams). */
CHECK_SIZEOF(BlackBull0412VarParam, 0x1B4);

/* Original RTTI names (BlackBullCtrlUnit, BlackBull0412CtrlUnit,
 * BlackBull0412CtrlUnit_MoveMotion, BlackBull0412CtrlUnit_FixLookCharCamera). Parameter pointers
 * are borrowed from the caller and must remain valid for the unit's lifetime. */
class BlackBullCtrlUnit : public virtual BossCtrlUnit {
  public:
    /* Mode numbers stored in BossVarParam::m_mode and m_nextMode (names inferred from the
     * BlackBull0210ModeCtrlUnit_* and BlackBull0412ModeCtrlUnit_* RTTI class names). Both stages
     * share one numbering: MODE_CHASE, MODE_DIZZY and MODE_MOVETEST have units only in
     * BlackBull0210, and MODE_ATK_CHARGE only in BlackBull0412. */
    enum Mode {
        MODE_NONE = 0,
        MODE_EDIT = 1,
        MODE_WAIT = 2,
        MODE_CHASE = 3,
        MODE_ESCAPE = 4,
        MODE_DIZZY = 5,
        MODE_GET_COMBO = 6,
        MODE_GET_ATK = 7,
        MODE_BELOW_HALF = 8,
        MODE_DEATH = 9,
        MODE_ATK_BREATH = 10,
        MODE_ATK_WAVERING = 11,
        MODE_ATK_CHARGE = 12,
        MODE_ATK_CLOSERANGE = 13,
        MODE_START = 14,
        MODE_MOVETEST = 15
    };

    //! @bug The virtual base is given m_blackBullParam before it is set. The read never happens:
    //! BlackBullCtrlUnit is abstract, so the most derived unit always constructs BossCtrlUnit
    //! itself.
#ifdef SHADOW_MATCHING
    BlackBullCtrlUnit(BlackBullVarParam *param)
        : BossCtrlUnit(m_blackBullParam), m_blackBullParam(param) {}
#else
    BlackBullCtrlUnit(BlackBullVarParam *param) : BossCtrlUnit(param), m_blackBullParam(param) {}
#endif
    virtual ~BlackBullCtrlUnit() {}

    /* 0x08 */ BlackBullVarParam *m_blackBullParam;
};
CHECK_SIZEOF(BlackBullCtrlUnit, 0x1C);

class BlackBull0412CtrlUnit : public BlackBullCtrlUnit {
  public:
    BlackBull0412CtrlUnit(BlackBull0412VarParam *param)
        : BossCtrlUnit(param), BlackBullCtrlUnit(param), m_blackBull0412Param(param) {}
    virtual ~BlackBull0412CtrlUnit() {}

    /* 0x0C */ BlackBull0412VarParam *m_blackBull0412Param;
};
CHECK_SIZEOF(BlackBull0412CtrlUnit, 0x20);

/* Selects and blends the flying motions (BKBOSS2C_FLY, _HOVERA to _HOVERC, _TURN and _TURNR of
 * BlackBull0412Motion) based on m_remainingTurn (radians, compared against m_params.turnMotionAngle
 * and m_params.turnHardAngle in degrees) and motion flags. Update requires non-null
 * m_blackBull0412Param and m_blackBull0412Param->m_motion. */
class BlackBull0412CtrlUnit_MoveMotion : public BlackBull0412CtrlUnit {
  public:
    BlackBull0412CtrlUnit_MoveMotion(BlackBull0412VarParam *param);
    virtual ~BlackBull0412CtrlUnit_MoveMotion();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackBull0412CtrlUnit_MoveMotion, 0x20);

/* Updates BossCtrlUnit_FixLookCharCamera fields (m_behindOffset, m_headOffset, m_offset) from a
 * three-state selector (m_cameraState) driven by m_playerPosition.y and m_targetDistance vs
 * m_params.closeRangeDistance. UpdateCondition requires non-null m_blackBull0412Param. */
class BlackBull0412CtrlUnit_FixLookCharCamera : public BlackBull0412CtrlUnit,
                                                public BossCtrlUnit_FixLookCharCamera {
  public:
    /* Camera framing selector stored in m_cameraState (names inferred from UpdateCondition:
     * four-byte enumeration in the GameCube builds, single-byte enumeration in the PS2 release). */
    enum CameraState {
        CAMERA_STATE_RESET = 0,
        CAMERA_STATE_HIGH_PLAYER = 1,
        CAMERA_STATE_LOW_PLAYER = 2
    };

    BlackBull0412CtrlUnit_FixLookCharCamera(BlackBull0412VarParam *param);
    virtual ~BlackBull0412CtrlUnit_FixLookCharCamera();
    virtual bool Update(float arg);
    virtual bool UpdateCondition();

    /* 0x40 */ CameraState m_cameraState; /* name inferred */
};
CHECK_SIZEOF(BlackBull0412CtrlUnit_FixLookCharCamera, 0x54);

/* BlackBull0412ModeCtrlUnit (class name from RTTI): the BlackBull0412 boss's mode unit. Its
 * Update and CreateUnit are out of line elsewhere. */
class BlackBull0412ModeCtrlUnit : public BlackBull0412CtrlUnit, public BossModeCtrlUnit {
  public:
    BlackBull0412ModeCtrlUnit(BlackBull0412VarParam *param)
        : BossCtrlUnit(param), BlackBull0412CtrlUnit(param), BossModeCtrlUnit(param) {}
    virtual ~BlackBull0412ModeCtrlUnit();
    virtual bool Update(float arg);
    virtual BossCtrlUnit *CreateUnit(int mode);
};
CHECK_SIZEOF(BlackBull0412ModeCtrlUnit, 0x2C);

#endif
