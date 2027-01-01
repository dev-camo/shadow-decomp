#ifndef GAME_BOSS_HEAVYDOG_HEAVYDOGVARPARAM_H
#define GAME_BOSS_HEAVYDOG_HEAVYDOGVARPARAM_H

#include "Game/Boss/BossCharInfo.h"
#include "Game/Boss/BossVarParam.h"
#include "Game/Common/LockonTarget.h"
#include "Game/Common/Target.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

struct EnemyMotionAttribute;

/* The constructors and destructors below are inline. The linker keeps the copies in the
 * HEAVY_DOG_0410 unit (constructors 0x8024EDFC and 0x8024ED74, destructors 0x8024E1C4 and
 * 0x8024E16C); the HEAVY_DOG_0510 unit's variables call HeavyDogVarParam's constructor and
 * destructor there (0x802541AC, 0x802539E4). */

/* The 0x74-byte block of tuning parameters at 0x74 of HeavyDogVarParam (struct and member names
 * inferred from their uses across the Heavy Dog units; unread members keep placeholder names).
 * HeavyDog0510::Init overrides arrivalDistance with 0.5f * barrierHeight; both bosses copy
 * launcherHealth to HeavyDogVarParam::m_launcherHealth and pass shadowSize to BossCtrlUnit_Shadow.
 */
struct HeavyDogParams {
    HeavyDogParams() {
        moveSpring = 0.55f;
        moveDrag = 1.2f;
        orbitSpring = 0.55f;
        orbitDrag = 1.2f;
        arrivalDistance = 30.0f;
        moveSpeedThreshold = 20.0f;
        engineTiltAccel = 20.0f;
        turnSpeed = 65.0f;
        field_0x20 = 5.0f;
        hitInvincibleTime = 0.5f;
        canopyDarkGaugePerDamage = 200;
        launcherDarkGaugePerDamage = 200;
        field_0x30 = 3;
        field_0x34 = 200.0f;
        field_0x38 = 10.0f;
        cameraDisableDist = 150.0f;
        targetFollowSpeed = 280.0f;
        energyChargeTime = 15.0f;
        launcherHealth = 20.0f;
        launcherReloadTime = 2.0f;
        launcherAimOffset = 25.0f;
        launcherAimSpeed = 45.0f;
        launcherDropAmmo = 10;
        barrierRadius = 300.0f;
        barrierHeight = 10.0f;
        barrierDuration = 3.5f;
        chaseStepDistance = 150.0f;
        escapeStepDistance = 200.0f;
        shadowSize = 40.0f;
    }

    /* Spring constant and velocity damping for movement in 0410 Move and vertical movement in 0510
     * Move. */
    /* 0x00 */ float moveSpring;
    /* 0x04 */ float moveDrag;
    /* Angular spring constant and damping for orbital movement in 0510 Move. */
    /* 0x08 */ float orbitSpring;
    /* 0x0C */ float orbitDrag;
    /* Distance threshold in Rotate (turning toward velocity when m_destinationDistance exceeds it)
     * and vertical reach threshold in 0510 CHASE (overridden to 0.5f * barrierHeight by
     * HeavyDog0510::Init). */
    /* 0x10 */ float arrivalDistance;
    /* Speed threshold below which ATK_BARRIER deploys the barrier and above which 0510 Move plays
     * its flight sound. */
    /* 0x14 */ float moveSpeedThreshold;
    /* Horizontal acceleration threshold in HeavyDogCtrlUnit_Engine::OnTiltNode: below it the
     * thruster tilts forward; at or above it the tilt direction follows the acceleration. */
    /* 0x18 */ float engineTiltAccel;
    /* Yaw turn speed in degrees per second in HeavyDogCtrlUnit_Rotate. */
    /* 0x1C */ float turnSpeed;
    /* Set in the constructor; unread in retail code. */
    /* 0x20 */ float field_0x20;
    /* Post-hit invincibility duration in GET_ATK (seconds). No code stores
     * HeavyDogCtrlUnit::MODE_GET_ATK in m_nextMode, so neither boss enters GET_ATK in retail
     * code. */
    /* 0x24 */ float hitInvincibleTime;
    /* Dark gauge points added per unit of damage taken on the canopy and on a launcher. */
    /* 0x28 */ s32 canopyDarkGaugePerDamage;
    /* 0x2C */ s32 launcherDarkGaugePerDamage;
    /* The next three are set in the constructor; unread in retail code. */
    /* 0x30 */ s32 field_0x30;
    /* 0x34 */ float field_0x34;
    /* 0x38 */ float field_0x38;
    /* Horizontal distance below which 0510 FixLookCharCamera disables itself when the player is
     * below the boss. */
    /* 0x3C */ float cameraDisableDist;
    /* Maximum speed at which m_targetPosition tracks m_playerPosition (units/sec). */
    /* 0x40 */ float targetFollowSpeed;
    /* Initial energy capacity copied to m_maxEnergy and m_energy (seconds to charge). */
    /* 0x44 */ float energyChargeTime;
    /* Damage threshold for destroying a launcher (copied to m_launcherHealth). */
    /* 0x48 */ float launcherHealth;
    /* Seconds a launcher takes to reload before firing again. */
    /* 0x4C */ float launcherReloadTime;
    /* Degrees added to the angle from straight up to m_targetPosition (atan2(horizontal distance,
     * height)); the barrel rises to the sum, at most 45 degrees. launcherAimSpeed is the pitch rate
     * in degrees per second. */
    /* 0x50 */ float launcherAimOffset;
    /* 0x54 */ float launcherAimSpeed;
    /* Ammo count of the scattering weapon dropped when a launcher is destroyed. */
    /* 0x58 */ s32 launcherDropAmmo;
    /* Barrier full radius, total vertical hit height, and duration (seconds). */
    /* 0x5C */ float barrierRadius;
    /* 0x60 */ float barrierHeight;
    /* 0x64 */ float barrierDuration;
    /* Quadrant step distances for m_destination in 0410 CHASE and 0410 ESCAPE. */
    /* 0x68 */ float chaseStepDistance;
    /* 0x6C */ float escapeStepDistance;
    /* Radius passed to BossCtrlUnit_Shadow in HeavyDog0410::Init and HeavyDog0510::Init. */
    /* 0x70 */ float shadowSize;
};
CHECK_SIZEOF(HeavyDogParams, 0x74);

/* An 8-byte launcher state entry in HeavyDogVarParam::m_launchers (struct and member names inferred
 * from HeavyDogCtrlUnit_RocketLauncher, AttackCallbackCanopy, Rotate, and the mode units). */
struct HeavyDogLauncherSlot {
    /* Nonzero while the launcher is still active (cleared once RocketLauncher::Update handles
     * destruction). */
    /* 0x0 */ u8 active;
    /* Set when launcher health falls below zero (m_launcherHealth < 0.0f); RocketLauncher::Update
     * then drops the weapon and clears active. */
    /* 0x1 */ u8 destroyed;
    /* Set by mode units to request firing; cleared each frame by RocketLauncher::Update. */
    /* 0x2 */ u8 fireRequested;
    /* Launcher yaw heading relative to body node 4010 (radians), subtracted in Rotate::Update. */
    /* 0x4 */ float yawOffset;
};
CHECK_SIZEOF(HeavyDogLauncherSlot, 0x8);

/* HeavyDogVarParam (class name from RTTI, with BossVarParam as its only base): the variables of the
 * Heavy Dog bosses. Member names other than placeholders are inferred from their uses across the
 * Heavy Dog units and shared boss VarParam conventions. */
struct HeavyDogVarParam : public BossVarParam {
    HeavyDogVarParam() {
        m_charInfo = boost::shared_ptr<BossCharInfo>(new BossCharInfo(CharInfo::ID_HEAVY_DOG));
        m_launcherHealth = 0.0f;
        m_velocity = g_zeroVector;
        m_acceleration = g_zeroVector;
        m_moveStopped = 0;
        m_turnStopped = 0;
        m_damaged = 0;
        m_faceVelocity = 1;
        field_0x1C8 = 0;
        m_comboHits = 0;
        m_motionAttribute = 0;
        /* Two statements: the original stores m_maxEnergy and loads it back for m_energy, which a
         * chained assignment does not do. */
        m_maxEnergy = m_params.energyChargeTime;
        m_energy = m_maxEnergy;
        m_launcherCount = 0;
        m_selectedLauncher = 0;
        m_remainingLaunchers = 0;
        m_pushRatio.y = 0.0f;
        m_turnSpeed = 0.0f;
        m_lockonTarget = boost::shared_ptr<Weapon::LockonTarget>(new Weapon::LockonTarget());
    }
    virtual ~HeavyDogVarParam() {}

    /* 0x074 */ HeavyDogParams m_params;
    /* Remaining damage before the next launcher breaks (set from m_params.launcherHealth). */
    /* 0x0E8 */ float m_launcherHealth;
    /* Starting position copied from m_charInfo->m_position in HeavyDog0410/0510::Init. */
    /* 0x0EC */ Vector3 m_homePosition;
    /* Target position updated by mode units and approached by Move. */
    /* 0x0F8 */ Vector3 m_destination;
    /* Target polar angle around the origin (radians) used by HeavyDog0510CtrlUnit_Move. */
    /* 0x104 */ float m_destOrbitAngle;
    /* Distance from boss to m_destination in 0410 Move, or |m_destination.y - boss.y| in 0510 Move;
     * compared against m_params.arrivalDistance in Rotate. */
    /* 0x108 */ float m_destinationDistance;
    /* Wrapped difference heading - m_charInfo->m_rotation.y computed at the end of Rotate::Update;
     * unread afterwards. */
    /* 0x10C */ float m_remainingTurn;
    /* Boss polar angle around the origin (atan2(-x, -z), radians). */
    /* 0x110 */ float m_orbitAngle;
    /* Nonzero disables movement in Move::Update and zeroes m_velocity and m_acceleration. */
    /* 0x114 */ u8 m_moveStopped;
    /* Nonzero disables yaw turning in Rotate::Update and zeroes m_turnSpeed. */
    /* 0x115 */ u8 m_turnStopped;
    /* Nonzero allows Rotate::Update to face m_velocity while moving; cleared by 0410/0510::Init.
     */
    /* 0x116 */ u8 m_faceVelocity;
    /* Set by Canopy/RocketLauncher OnDamage; tested and cleared by 0510 ESCAPE to flip
     * m_destOrbitAngle away from the player. */
    /* 0x117 */ u8 m_damaged;
    /* Distance travelled since the last reset (accumulated in Move, compared with
     * m_mineDropDistance in 0410 ESCAPE and cleared in 0410 ATK_BARRIER/ESCAPE). */
    /* 0x118 */ float m_travelDistance;
    /* Current boss velocity and acceleration vectors. */
    /* 0x11C */ Vector3 m_velocity;
    /* 0x128 */ Vector3 m_acceleration;
    /* Signed yaw turn rate in radians per second computed in Rotate::Update. */
    /* 0x134 */ float m_turnSpeed;
    /* Index into m_launchers of the currently selected launcher (0..m_launcherCount - 1). */
    /* 0x138 */ s32 m_selectedLauncher;
    /* Total registered launchers (incremented by HeavyDogCtrlUnit_RocketLauncher up to 7). */
    /* 0x13C */ s32 m_launcherCount;
    /* Count of intact launchers remaining (watched by CheckLauncherNum). */
    /* 0x140 */ s32 m_remainingLaunchers;
    /* Launcher slot array (both bosses register 7 launchers, limit g_heavyDogMaxLaunchers). */
    /* 0x144 */ HeavyDogLauncherSlot m_launchers[7];
    /* Rate-limited player position (chasing m_playerPosition at m_params.targetFollowSpeed).
     * GetStatus's constructor seeds m_targetPosition, m_previousTargetPosition and m_playerPosition
     * in builds without SHADOW_MATCHING. */
    /* 0x17C */ Vector3 m_targetPosition;
    /* Previous update's m_targetPosition, used to limit step length in GetStatus::Update. */
    /* 0x188 */ Vector3 m_previousTargetPosition;
    /* Unsmoothed player position copied in GetStatus::Update. */
    /* 0x194 */ Vector3 m_playerPosition;
    /* Optional Target kept at m_targetPosition in GetStatus::Update if non-null; never assigned. */
    /* 0x1A0 */ boost::shared_ptr<Target> m_target;
    /* Lock-on target mirrored from the player in GetStatus and passed to fired rockets. */
    /* 0x1A8 */ boost::shared_ptr<Weapon::LockonTarget> m_lockonTarget;
    /* Horizontal distance from boss to m_targetPosition computed in GetStatus::Update. */
    /* 0x1B0 */ float m_targetDistance;
    /* Vertical distance |m_targetPosition.y - boss.y| computed in GetStatus::Update. */
    /* 0x1B4 */ float m_targetHeightDiff;
    /* Polar angle of m_targetPosition around the origin (or player facing within 10 units). */
    /* 0x1B8 */ float m_targetOrbitAngle;
    /* Yaw angle from boss to m_targetPosition in radians computed in GetStatus::Update. */
    /* 0x1BC */ float m_targetAngle;
    /* Current barrier charge and capacity (seconds; DispEnergy increments m_energy toward
     * m_maxEnergy; ATK_BARRIER sets m_energy above m_maxEnergy, to -1 during barrier, then 0). */
    /* 0x1C0 */ float m_energy;
    /* 0x1C4 */ float m_maxEnergy;
    /* Cleared in the constructor; unread in retail code. */
    /* 0x1C8 */ u8 field_0x1C8;
    /* 0x1C9 */ u8 field_0x1C9[0x1D0 - 0x1C9]; /* unknown */
    /* Cleared in the constructor and incremented in GET_ATK (same role as EggMecaVarParam and
     * BlackDoomVarParam); nothing reads it, and no code stores HeavyDogCtrlUnit::MODE_GET_ATK in
     * m_nextMode to enter GET_ATK. */
    /* 0x1D0 */ s32 m_comboHits;
    /* The payload of MOTION_EVENT_ATTRIBUTE, stored by HeavyDogCtrlUnit_CheckMotionAttribute's
     * handler (0x8024A590) like EggMecaVarParam::m_motionAttribute. */
    /* 0x1D4 */ const EnemyMotionAttribute *m_motionAttribute;
};
CHECK_SIZEOF_GC(HeavyDogVarParam, 0x1D8);

/* HeavyDog0410VarParam (class name from RTTI; bases HeavyDogVarParam and BossVarParam): the
 * variables of the HEAVY_DOG_0410 boss. Member names other than field_0x1FC are inferred from
 * HeavyDog0410CtrlUnit_Mine and HeavyDog0410ModeCtrlUnit. */
struct HeavyDog0410VarParam : public HeavyDogVarParam {
    HeavyDog0410VarParam() {
        m_mineDropDistance = 85.0f;
        m_mineTargetDistance = 60.0f;
        m_mineHorizontalSpeed = 40.0f;
        m_mineVerticalSpeed = 40.0f;
        m_mineLifetime = 5.0f;
        m_mineBlinkDuration = 1.0f;
        m_mineRemoveDelay = 0.5f;
        m_mineSpring = 1.5f;
        m_mineDrag = 1.2f;
        field_0x1FC = 10.0f;
    }
    virtual ~HeavyDog0410VarParam() {}

    /* Travel distance threshold in 0410 ESCAPE before dropping a mine. */
    /* 0x1D8 */ float m_mineDropDistance;
    /* Distance from node 4010 toward m_playerPosition for a launched mine's destination. */
    /* 0x1DC */ float m_mineTargetDistance;
    /* Initial horizontal and vertical launch speeds of a dropped mine. */
    /* 0x1E0 */ float m_mineHorizontalSpeed;
    /* 0x1E4 */ float m_mineVerticalSpeed;
    /* Mine state durations (seconds): active hover (state 0), warning blink (state 2), and how long
     * an exploded mine stays, invisible, before its unit ends (state 4). */
    /* 0x1E8 */ float m_mineLifetime;
    /* 0x1EC */ float m_mineBlinkDuration;
    /* 0x1F0 */ float m_mineRemoveDelay;
    /* Spring constant and velocity damping for mine movement to m_destination in Mine::Update. */
    /* 0x1F4 */ float m_mineSpring;
    /* 0x1F8 */ float m_mineDrag;
    /* Set in the constructor; unread in retail code. */
    /* 0x1FC */ float field_0x1FC;
};
CHECK_SIZEOF_GC(HeavyDog0410VarParam, 0x200);

#endif
