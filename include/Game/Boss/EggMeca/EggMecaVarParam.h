#ifndef GAME_BOSS_EGGMECA_EGGMECAVARPARAM_H
#define GAME_BOSS_EGGMECA_EGGMECAVARPARAM_H

#include "Game/Boss/BossCharInfo.h"
#include "Game/Boss/BossFile.h"
#include "Game/Boss/BossMotionId.h"
#include "Game/Boss/BossVarParam.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

struct EnemyMotionAttribute;

/* The two constructors below are inline: every Egg Mecha unit emits its own copies, and the linker
 * keeps the first (0x802E9E04 and 0x802E9FF0, in the EGG_MECA_0511 unit); the bodies here compile
 * to the instructions of those copies. The literals that only the discarded copies use are dropped
 * with them, which is why the other Egg Mecha units' literal pools have 0.0 and 1.0 ahead of 25.0,
 * although their static initialisers use 25.0 before 1.0. The destructor is inline too. Its copy
 * (0x802E9768) follows the destructor of the EGG_MECA_0511 task here, but in the PS2 release
 * (SLUS-21261, 0x5EFF00) it stands among the functions of the EGG_MECA_0411 task. */

/* The 0x120-byte block of settings at 0x74 of EggMecaVarParam (type and member names inferred from
 * their uses across EggMecaCtrlUnit, EggMecaModeCtrlUnit and EggMeca310/411/511). The Egg Mecha
 * units' Init functions override dashDistance; EggMeca310 and EggMeca411 also override
 * shootDistance, and EggMeca511 overrides belowHalfCameraMotion and belowHalfMotion. */
struct EggMecaParams {
    EggMecaParams() {
        turnSpeed = 120.0f;
        dashTurnSpeed = 120.0f;
        landingTurnSpeed = 90.0f;
        shootTurnSpeed = 120.0f;
        laserReadyTurnSpeed = 0.0f;
        laserTurnSpeed = 0.0f;
        waitTime = 1.0f;
        hitInvincibleTime = 0.5f;
        heroGaugePerDamage = 100;
        maxComboHits = 3;
        targetFollowSpeed = MetersToUnits(28.0f);
        maxComboDamage = 10.0f;
        dashDistance = MetersToUnits(30.0f);
        shootDistance = MetersToUnits(35.0f);
        jumpHeight = MetersToUnits(2.0f);
        throwHeight = MetersToUnits(1.5f);
        field_0x40 = dashDistance;
        jumpLength = MetersToUnits(5.0f);
        landingDistance = MetersToUnits(5.0f);
        gravity = MetersToUnits(43.0f);
        jumpAngle = 22.5f;
        dashAcceleration = MetersToUnits(500.0f);
        dashDrag = 2.0f;
        ironBallRadius = MetersToUnits(1.25f);
        ironBallRollRadius = MetersToUnits(2.5f);
        shockWaveRadius = MetersToUnits(10.0f);
        field_0x68 = MetersToUnits(100.0f);
        shockWaveTime = 0.25f;
        shakeDuration = 0.3f;
        shakeAmplitude = 1.24f;
        shakeFrequency = 10.0f;
        ironBallFadeTime = 0.35f;
        ironBallLandingDistance = MetersToUnits(1.5f);
        laserChargeTime = 0.5f;
        laserFireTime = 1.5f;
        field_0x8C = 3.0f;
        laserHitRadius = MetersToUnits(1.0f);
        laserEffectLength = MetersToUnits(9.0f);
        laserYawSweep = 30.0f;
        laserPitchSweep = 10.0f;
        laserDamage = 5.0f;
        laserAngle = 45.0f;
        frontAngle = 90.0f;
        messageInterval = 8.0f;
        attackMoveTime = 10.0f;
        rollAcceleration = 45.0f;
        rollDrag = 4.0f;
        minRollSpeed = g_pi;
        bombGrowTime = 1.0f;
        bombStartDistance = MetersToUnits(6.0f);
        bombEndDistance = MetersToUnits(45.0f);
        bombCount = 8;
        bombSpeed = MetersToUnits(40.0f);
        bombAcceleration = MetersToUnits(30.0f);
        bombDrag = 0.0f;
        bombAngularSpeed = 0.25f * g_pi;
        bombHeight = MetersToUnits(3.0f);
        bombRadius = MetersToUnits(2.5f);
        areaHalfWidth = MetersToUnits(48.0f);
        areaRadius = MetersToUnits(37.0f);
        areaInnerRadius = MetersToUnits(15.0f);
        areaOuterRadius = MetersToUnits(38.0f);
        cameraDistance = MetersToUnits(9.0f);
        cameraHeight = MetersToUnits(1.6f);
        cameraLookOffsetY = 0.0f;
        cameraLookOffsetZ = 0.0f;
        field_0x108 = MetersToUnits(2.25f);
        field_0x10C = 0;
        field_0x10D = 0;
        belowHalfCameraMotion = EggMecaFile::CAM_EGGBOSS_DAMAGE_CAMERA1_SNB;
        belowHalfMotion = EggMecaMotion::EGGBOSS_DAMAGE;
        outOfReachHeight = MetersToUnits(14.0f);
        outOfReachRadius = MetersToUnits(37.0f);
    }

    /* Turn speeds in degrees per second copied into EggMecaVarParam::m_turnSpeedDegrees by the
     * corresponding modes (WAIT/ATK_BOMB/ATK_SHOOT end, DASH, ATK_JUMP landing, ATK_SHOOT start,
     * ATK_LASER wind-up, ATK_LASER charge/fire). */
    /* 0x00 */ float turnSpeed;
    /* 0x04 */ float dashTurnSpeed;
    /* 0x08 */ float landingTurnSpeed;
    /* 0x0C */ float shootTurnSpeed;
    /* 0x10 */ float laserReadyTurnSpeed;
    /* 0x14 */ float laserTurnSpeed;
    /* Wait duration in WAIT and combo window in GET_COMBO (seconds). */
    /* 0x18 */ float waitTime;
    /* Post-hit invincibility duration in GET_ATK (seconds). */
    /* 0x1C */ float hitInvincibleTime;
    /* Multiplied by incoming damage and added to the hero gauge in OnDamage. */
    /* 0x20 */ s32 heroGaugePerDamage;
    /* Combo hit limit in GET_COMBO. */
    /* 0x24 */ s32 maxComboHits;
    /* Maximum speed at which m_targetPosition tracks the player (units/sec). */
    /* 0x28 */ float targetFollowSpeed;
    /* Cumulative damage limit above which GET_COMBO ends and GET_ATK keeps invincibility. */
    /* 0x2C */ float maxComboDamage;
    /* Close-range threshold (DASH in 310/511/MOVE, ATK_BOMB in 411) and max dash reach. */
    /* 0x30 */ float dashDistance;
    /* Far-range threshold for ATK_SHOOT in WAIT and MOVE. */
    /* 0x34 */ float shootDistance;
    /* Peak height of ATK_JUMP and extra apex height of an iron-ball throw. */
    /* 0x38 */ float jumpHeight;
    /* 0x3C */ float throwHeight;
    /* Copied from dashDistance in the constructor; unread. */
    /* 0x40 */ float field_0x40;
    /* Jump reach after DASH and standoff distance before the target on landing. */
    /* 0x44 */ float jumpLength;
    /* 0x48 */ float landingDistance;
    /* Downward acceleration for ATK_JUMP and the thrown iron ball. */
    /* 0x4C */ float gravity;
    /* Full frontal cone angle (degrees) for ending DASH with ATK_JUMP. */
    /* 0x50 */ float jumpAngle;
    /* Forward acceleration and drag used by DASH. */
    /* 0x54 */ float dashAcceleration;
    /* 0x58 */ float dashDrag;
    /* Iron-ball hit-sweep radius (normal and while rolling) and shock-wave end radius. */
    /* 0x5C */ float ironBallRadius;
    /* 0x60 */ float ironBallRollRadius;
    /* 0x64 */ float shockWaveRadius;
    /* Set to 100 m in the constructor; unread. */
    /* 0x68 */ float field_0x68;
    /* Shock-wave growth duration (seconds) and camera-shake parameters on impact. */
    /* 0x6C */ float shockWaveTime;
    /* 0x70 */ float shakeDuration;
    /* 0x74 */ float shakeAmplitude;
    /* 0x78 */ float shakeFrequency;
    /* Iron-ball fade-out/in duration (seconds) and standoff distance before the target. */
    /* 0x7C */ float ironBallFadeTime;
    /* 0x80 */ float ironBallLandingDistance;
    /* Laser charge and firing durations (seconds). */
    /* 0x84 */ float laserChargeTime;
    /* 0x88 */ float laserFireTime;
    /* Set to 3.0 in the constructor; unread. */
    /* 0x8C */ float field_0x8C;
    /* Laser end-sphere sweep radius, beam-effect unit length, sweep angles (degrees) and damage. */
    /* 0x90 */ float laserHitRadius;
    /* 0x94 */ float laserEffectLength;
    /* 0x98 */ float laserYawSweep;
    /* 0x9C */ float laserPitchSweep;
    /* 0xA0 */ float laserDamage;
    /* Full frontal cone angles (degrees) in stage 511 for firing lasers and suppressing message
     * 0xD8, and cooldown (seconds) between repeats of message 0xD8. */
    /* 0xA4 */ float laserAngle;
    /* 0xA8 */ float frontAngle;
    /* 0xAC */ float messageInterval;
    /* Duration of ATK_MOVE (seconds) and upper-body roll acceleration, drag and return
     * threshold. */
    /* 0xB0 */ float attackMoveTime;
    /* 0xB4 */ float rollAcceleration;
    /* 0xB8 */ float rollDrag;
    /* 0xBC */ float minRollSpeed;
    /* Bomb growth time, start/end radii, count, speed/acceleration/drag, orbit speed, height and
     * hit-sweep radius. */
    /* 0xC0 */ float bombGrowTime;
    /* 0xC4 */ float bombStartDistance;
    /* 0xC8 */ float bombEndDistance;
    /* 0xCC */ s32 bombCount;
    /* 0xD0 */ float bombSpeed;
    /* 0xD4 */ float bombAcceleration;
    /* 0xD8 */ float bombDrag;
    /* 0xDC */ float bombAngularSpeed;
    /* 0xE0 */ float bombHeight;
    /* 0xE4 */ float bombRadius;
    /* Arena bounds in AdjustCircleArea: stage 310 square half-width, stage 411 radius, and stage
     * 511 below-half ring inner/outer radii. */
    /* 0xE8 */ float areaHalfWidth;
    /* 0xEC */ float areaRadius;
    /* 0xF0 */ float areaInnerRadius;
    /* 0xF4 */ float areaOuterRadius;
    /* Base camera distance, height and look-target Y/Z offsets for FixLookCharCamera. */
    /* 0xF8 */ float cameraDistance;
    /* 0xFC */ float cameraHeight;
    /* 0x100 */ float cameraLookOffsetY;
    /* 0x104 */ float cameraLookOffsetZ;
    /* Set in the constructor; unread. */
    /* 0x108 */ float field_0x108;
    /* 0x10C */ u8 field_0x10C;
    /* 0x10D */ u8 field_0x10D;
    /* The file of the camera motion that is played in BELOW_HALF. */
    /* 0x110 */ s32 belowHalfCameraMotion;
    /* The motion of the BELOW_HALF unit, an EggMecaMotion::Id. The default is EGGBOSS_DAMAGE, which
     * stages 310 and 411 keep; stage 511 sets EGGBOSS_0511DAMAGE. */
    /* 0x114 */ s32 belowHalfMotion;
    /* Stage 411 target height and origin radius above/within which the player is out of reach. */
    /* 0x118 */ float outOfReachHeight;
    /* 0x11C */ float outOfReachRadius;
};
CHECK_SIZEOF(EggMecaParams, 0x120);

/* EggMecaVarParam (class name from RTTI, with BossVarParam as its only base): the variables of the
 * Egg Mecha bosses. Member names other than placeholders are inferred from their uses across the
 * Egg Mecha units (and shared boss VarParam layout for m_destination, m_homePosition and
 * m_moveStopped). */
struct EggMecaVarParam : public BossVarParam {
    EggMecaVarParam() {
        m_charInfo = boost::shared_ptr<BossCharInfo>(new BossCharInfo(CharInfo::ID_EGG_MECA));
        m_hp = 0.0f;
        m_modelOffset = g_zeroVector;
        m_playerOnGround = 0;
        m_moveStopped = 0;
        m_turnStopped = 0;
        m_targetFixed = 0;
        field_0x1B7 = 1;
        m_comboHits = 0;
        m_totalDamage = 0.0f;
        m_motionAttribute = 0;
        m_requestedIronBallState = -1;
        m_ironBallState = 0;
        m_ironBallReady = 1;
        m_requestedLaserStates[1] = -1;
        m_requestedLaserStates[0] = -1;
        m_laserStates[1] = 0;
        m_laserStates[0] = 0;
        m_rollingUpper = 0;
        m_messageTimer = 0.0f;
        m_auraVisible = 1;
        m_attacksCanceled = 0;
#ifndef SHADOW_MATCHING
        //! @bug The original never initializes m_dashStartPosition. In stage 511 only
        //! EggMecaModeCtrlUnit_WAIT::ChooseNextMode511 requests MODE_DASH, and it does not store
        //! the start position, so DASH::CheckDashEnd reads the vector unset (USA (GUPE8P)
        //! 0x802AA404). Builds without SHADOW_MATCHING start it at the origin.
        m_dashStartPosition.x = 0.0f;
        m_dashStartPosition.y = 0.0f;
        m_dashStartPosition.z = 0.0f;
#endif
    }
    virtual ~EggMecaVarParam() {}

    /* 0x074 */ EggMecaParams m_params;
    /* Set to the spawn position by EggMeca310/411/511::Init (same chained assignment as BlackBull
     * and HeavyDog VarParams); unread by Egg Mecha units. */
    /* 0x194 */ Vector3 m_destination;
    /* 0x1A0 */ Vector3 m_homePosition;
    /* 0x1AC */ u8 field_0x1AC[0x1B0 - 0x1AC];
    /* The turn left after EggMecaCtrlUnit_Move::Update (radians, wrapped to [-pi, pi]); unread. */
    /* 0x1B0 */ float m_remainingTurn;
    /* Set by standing modes, cleared by MOVE and DASH; unread by Egg Mecha units. */
    /* 0x1B4 */ u8 m_moveStopped;
    /* Set: EggMecaCtrlUnit_Move does not turn the boss. */
    /* 0x1B5 */ u8 m_turnStopped;
    /* Set: EggMecaCtrlUnit_GetStatus stops updating m_targetPosition from the player; never set. */
    /* 0x1B6 */ u8 m_targetFixed;
    /* Set to 1 in the constructor; unread. */
    /* 0x1B7 */ u8 field_0x1B7;
    /* Unread Vector3: 16-byte aligned and 0x10 bytes wide in the PS2 release (SLUS-21261), placing
     * m_turnSpeedDegrees at 0x1F4 (0x5887C4) and m_targetPosition at 0x200 (0x585998). */
    /* 0x1B8 */ Vector3 field_0x1B8;
    /* EggMecaCtrlUnit_Move's turn rate: m_turnSpeedDegrees in degrees/sec and m_turnSpeed in
     * radians/sec with the sign of the turn. */
    /* 0x1C4 */ float m_turnSpeed;
    /* 0x1C8 */ float m_turnSpeedDegrees;
    /* EggMecaCtrlUnit_GetStatus::Update moves m_targetPosition towards m_playerPosition by at
     * most m_params.targetFollowSpeed per second, keeping the previous value in
     * m_previousTargetPosition, and stores horizontal distance and yaw angle from the boss to it
     * in m_targetDistance and m_targetAngle. */
    /* 0x1CC */ Vector3 m_targetPosition;
    /* 0x1D8 */ Vector3 m_previousTargetPosition;
    /* 0x1E4 */ Vector3 m_playerPosition;
    /* 0x1F0 */ float m_targetDistance;
    /* 0x1F4 */ float m_targetAngle;
    /* Whether the player stands on the ground (IsPlayerOnGround), set by GetStatus::Update;
     * unread. */
    /* 0x1F8 */ u8 m_playerOnGround;
    /* Cumulative damage taken (OnDamage) and combo hit count (GET_ATK/GET_COMBO/WAIT). */
    /* 0x1FC */ float m_totalDamage;
    /* 0x200 */ s32 m_comboHits;
    /* Unread Vector3: 16-byte aligned and 0x10 bytes wide in the PS2 release (SLUS-21261), placing
     * m_motionAttribute at 0x270 (0x587F50) and m_ironBallPosition at 0x280 (0x57E214). */
    /* 0x204 */ Vector3 field_0x204;
    /* Boss position kept when WAIT (stage 310) or MOVE requests MODE_DASH; DASH ends once the
     * boss is m_params.dashDistance minus its jump reach away from it. Stage 511's request does
     * not store it (see the constructor). */
    /* 0x210 */ Vector3 m_dashStartPosition;
    /* The payload of MOTION_EVENT_ATTRIBUTE, stored by EggMecaCtrlUnit_CheckMotionAttribute's
     * OnMotionEvent (0x802A5A20, the store at 0x802A5AA8). */
    /* 0x21C */ const EnemyMotionAttribute *m_motionAttribute;
    /* Requested and active EggMecaCtrlUnit_IronBall::State values. */
    /* 0x220 */ s32 m_requestedIronBallState;
    /* 0x224 */ s32 m_ironBallState;
    /* The iron ball's position (EggMecaCtrlUnit_IronBall). */
    /* 0x228 */ Vector3 m_ironBallPosition;
    /* Requested and active EggMecaCtrlUnit_Laser::State values per laser (0 and 1). */
    /* 0x234 */ s32 m_requestedLaserStates[2];
    /* 0x23C */ s32 m_laserStates[2];
    /* Cooldown timer (seconds) for message 0xD8 in stage 511 WAIT. */
    /* 0x244 */ float m_messageTimer;
    /* Set once the iron ball has faded back in and is ready to throw. */
    /* 0x248 */ u8 m_ironBallReady;
    /* Set during ATK_MOVE to spin the upper body and use ironBallRollRadius. */
    /* 0x249 */ u8 m_rollingUpper;
    /* Set during START, BELOW_HALF and DEATH to show the aura models. */
    /* 0x24A */ u8 m_auraVisible;
    /* Set during BELOW_HALF and DEATH to cancel active lasers and bombs. */
    /* 0x24B */ u8 m_attacksCanceled;
};
CHECK_SIZEOF_GC(EggMecaVarParam, 0x24C);

#endif
