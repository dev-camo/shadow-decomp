#ifndef GAME_DEVILDOOMVARPARAM_H
#define GAME_DEVILDOOMVARPARAM_H

#include "Game/BossCharInfo.h"
#include "Game/BossVarParam.h"
#include "Game/SharedConstants.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

struct UnkMotionEventPayload_802A5A20;

/* The constructors and destructors below are inline; the copies the linker keeps are those of the
 * DEVIL_DOOM unit. */

/* The 0x118-byte block of settings at 0x74 of DevilDoomVarParam (struct name is a placeholder for
 * its weak constructor symbol at USA (GUPE8P) 0x8030C86C; member names and integer signedness are
 * inferred from their uses across the DEVIL_DOOM units). DevilDoomVarParam's constructor calls the
 * copy of this inline constructor at 0x8030C86C instead of expanding it. The constructor leaves
 * field_0xE8 uninitialised. */
struct UnkDevilDoomParams_8030C86C {
    UnkDevilDoomParams_8030C86C() {
        turnSpeed = 30.0f;
        chaosControlRadius = 1000.0f;
        heroGaugePerDamage = 500;
        targetFollowSpeed = 280.0f;
        inverseAngle = 120.0f;
        eyeOpenSpeed = 360.0f;
        eyeTrackBlendRate = 3.0f;
        neckTrackBlendRate = 2.0f;
        chaosControlDelay = 2.7f;
        chaosControlMinDistance = 100.0f;
        chaosControlMaxDistance = 3000.0f;
        psychoPrepareTime = 2.0f;
        psychoDuration = 15.0f;
        psychoThrowDelayMax = 2.0f;
        psychoThrowDelayMin = -1.0f;
        psychoRingObjectCount = 4;
        psychoSpawnMinY = -300.0f;
        psychoSpawnMaxY = -200.0f;
        psychoSpawnMaxSpeedY = 100.0f;
        psychoOrbitMinY = -50.0f;
        psychoOrbitMaxY = 50.0f;
        psychoOrbitMinRadius = 250.0f;
        psychoOrbitMaxRadius = 500.0f;
        psychoSpinSpeed = 45.0f;
        psychoBobPeriod = 3.0f;
        psychoBobHeight = 30.0f;
        psychoOrbitSpring = 1.5f;
        psychoDrag = 1.2f;
        psychoThrowSpinAccel = 250.0f;
        psychoThrowSpeed = 400.0f;
        psychoThrowLifetime = 5.0f;
        psychoFallGravity = -200.0f;
        psychoRingFallDelay = 3.0f;
        bitHealth = 6.0f;
        bitHeroGauge = 800;
        bitIdleOrbitSpeed = 2.0f;
        bitRespawnTime = 10.0f;
        bitFireCooldown = 2.0f;
        bitBlendTime = 1.0f;
        bitChargeTime = 1.5f;
        bitLaserSpeed = 800.0f;
        bitLaserScaleTime = 0.3f;
        bitLaserMinOvershoot = 100.0f;
        bitIdleFireRange = 100.0f;
        bitAppearInterval = 0.2f;
        bitSpinSpeed = 60.0f;
        bitPattern1Duration = 12.0f;
        bitPattern1OrbitSpeed = 2.0f;
        bitPattern1LaserLength = 300.0f;
        bitPattern2OrbitSpeed = 75.0f;
        bitPattern2ExpandRate = 1.0f;
        bitPattern2GroupInterval = 3.0f;
        bitPattern2LaserLength = 300.0f;
        bitPattern3Duration = 15.0f;
        bitPattern3OrbitSpeed = 2.0f;
        bitPattern3ReleaseInterval = 0.1f;
        bitPattern3LaserLength = 400.0f;
        bitPattern3ReleaseCount = 1;
        fireBreathSpeed = 600.0f;
        fireBreathCooldown = 5.0f;
        fireBreathRange = 800.0f;
        frontHalfAngle = 10.0f;
        wingHealth = 200.0f;
        wingAngleOffset = -5.0f;
        wingRadius = 120.0f;
        wingPivotOffset = 90.0f;
        wingOpenTime = 0.2f;
        wingHoldTime = 0.7f;
        wingCloseTime = 0.5f;
    }

    /* Boss yaw turning speed (degrees/sec) in DevilDoomCtrlUnit_Move::Update. */
    /* 0x000 */ float turnSpeed;
    /* Distance from the stage origin for CHAOS_CONTROL warp placement (in the direction of
     * m_targetPosition, or negated when m_targetDistance is below this value). */
    /* 0x004 */ float chaosControlRadius;
    /* Hero gauge points added per unit of eye damage in AttackCallbackEye::OnDamage. */
    /* 0x008 */ s32 heroGaugePerDamage;
    /* Maximum speed at which m_targetPosition follows m_playerPosition in GetStatus::Update. */
    /* 0x00C */ float targetFollowSpeed;
    /* Yaw-delta threshold (degrees) in WAIT::Update that requests INVERSE. */
    /* 0x010 */ float inverseAngle;
    /* Eye open/close rotation speed (degrees/sec) in AdjustEye::OnMotionCallback. */
    /* 0x014 */ float eyeOpenSpeed;
    /* Blend-weight rate per second for AdjustEye and AdjustNeck. */
    /* 0x018 */ float eyeTrackBlendRate;
    /* 0x01C */ float neckTrackBlendRate;
    /* Delay in CHAOS_CONTROL (seconds) before warping and leaving the mode. */
    /* 0x020 */ float chaosControlDelay;
    /* Horizontal m_targetDistance bounds checked by CheckInterrupt to request CHAOS_CONTROL. */
    /* 0x024 */ float chaosControlMinDistance;
    /* 0x028 */ float chaosControlMaxDistance;
    /* Hold time on motion 6 in ATK_PSYCHO_PREPARE (seconds) before requesting ATK_PSYCHO_THROW. */
    /* 0x02C */ float psychoPrepareTime;
    /* Duration of the psycho-object attack phase (seconds), stored into m_psychoTimer. */
    /* 0x030 */ float psychoDuration;
    /* Linear endpoints for ATK_PSYCHO_THROW's m_throwDelay at m_healthRatio 1 and 0 (seconds;
     * negative restarts before motion end). */
    /* 0x034 */ float psychoThrowDelayMax;
    /* 0x038 */ float psychoThrowDelayMin;
    /* Base count of category-0 (ring) psycho objects scaled by m_remainingTimeRatio (+ 1). */
    /* 0x03C */ s32 psychoRingObjectCount;
    /* Random spawn Y range (and fade-out threshold / spawn effect midpoint) for psycho objects. */
    /* 0x040 */ float psychoSpawnMinY;
    /* 0x044 */ float psychoSpawnMaxY;
    /* Upper bound on initial upward velocity when a psycho object spawns. */
    /* 0x048 */ float psychoSpawnMaxSpeedY;
    /* Random orbit height range [min, max] and orbit radius range [min, max] (max radius is also
     * ATK_PSYCHO_PREPARE's minimum m_targetDistance before requesting CHAOS_CONTROL). */
    /* 0x04C */ float psychoOrbitMinY;
    /* 0x050 */ float psychoOrbitMaxY;
    /* 0x054 */ float psychoOrbitMinRadius;
    /* 0x058 */ float psychoOrbitMaxRadius;
    /* Initial psycho-object spin speed (degrees/sec), vertical bob period (seconds) and height. */
    /* 0x05C */ float psychoSpinSpeed;
    /* 0x060 */ float psychoBobPeriod;
    /* 0x064 */ float psychoBobHeight;
    /* Spring stiffness in FollowOrbit and velocity damping in FollowOrbit and Fall. */
    /* 0x068 */ float psychoOrbitSpring;
    /* 0x06C */ float psychoDrag;
    /* Spin acceleration during windup (degrees/sec^2), launch speed, and max flight time (sec). */
    /* 0x070 */ float psychoThrowSpinAccel;
    /* 0x074 */ float psychoThrowSpeed;
    /* 0x078 */ float psychoThrowLifetime;
    /* Downward Y acceleration in Fall, and extra hover delay (seconds) for category-0 objects. */
    /* 0x07C */ float psychoFallGravity;
    /* 0x080 */ float psychoRingFallDelay;
    /* Bit starting health and Hero gauge awarded when a bit breaks. */
    /* 0x084 */ float bitHealth;
    /* 0x088 */ s32 bitHeroGauge;
    /* Idle bit-group orbit speed (degrees/sec), respawn wait (sec), and minimum fire interval. */
    /* 0x08C */ float bitIdleOrbitSpeed;
    /* 0x090 */ float bitRespawnTime;
    /* 0x094 */ float bitFireCooldown;
    /* Pose-blend duration (seconds) for bits/groups and charge duration before firing a laser. */
    /* 0x098 */ float bitBlendTime;
    /* 0x09C */ float bitChargeTime;
    /* BitLaser growth speed, width scale-in/out duration (sec), and minimum overshoot past max. */
    /* 0x0A0 */ float bitLaserSpeed;
    /* 0x0A4 */ float bitLaserScaleTime;
    /* 0x0A8 */ float bitLaserMinOvershoot;
    /* Idle bit proximity fire range, appear stagger interval (sec), and bit self-spin (deg/s). */
    /* 0x0AC */ float bitIdleFireRange;
    /* 0x0B0 */ float bitAppearInterval;
    /* 0x0B4 */ float bitSpinSpeed;
    /* Pattern 1 duration (sec), group orbit speed (deg/s), and fixed laser max length. */
    /* 0x0B8 */ float bitPattern1Duration;
    /* 0x0BC */ float bitPattern1OrbitSpeed;
    /* 0x0C0 */ float bitPattern1LaserLength;
    /* Pattern 2 group orbit speed (deg/s), ring expansion rate, group release interval (sec), and
     * following laser max length. */
    /* 0x0C4 */ float bitPattern2OrbitSpeed;
    /* 0x0C8 */ float bitPattern2ExpandRate;
    /* 0x0CC */ float bitPattern2GroupInterval;
    /* 0x0D0 */ float bitPattern2LaserLength;
    /* Pattern 3 duration (sec), group orbit speed (deg/s), random bit release interval (sec), fixed
     * laser max length, and max bits released per interval. */
    /* 0x0D4 */ float bitPattern3Duration;
    /* 0x0D8 */ float bitPattern3OrbitSpeed;
    /* 0x0DC */ float bitPattern3ReleaseInterval;
    /* 0x0E0 */ float bitPattern3LaserLength;
    /* 0x0E4 */ s32 bitPattern3ReleaseCount;
    /* 0x0E8 */ u8 field_0xE8[4]; /* uninitialised; not accessed by the decompiled code */
    /* Speed of the breath's tip (the boss breathes for 800 / fireBreathSpeed seconds), cooldown
     * (sec), and max m_targetDistance in WAIT::Update. */
    /* 0x0EC */ float fireBreathSpeed;
    /* 0x0F0 */ float fireBreathCooldown;
    /* 0x0F4 */ float fireBreathRange;
    /* Half-angle (degrees) around forward for ATK_FIRE, and dead zone around front/back for
     * WingControl::OnCommand and OnDamage. */
    /* 0x0F8 */ float frontHalfAngle;
    /* Wing starting health, CalcWingAngle degree offset, wing sphere/circle radius, and pivot
     * offset. */
    /* 0x0FC */ float wingHealth;
    /* 0x100 */ float wingAngleOffset;
    /* 0x104 */ float wingRadius;
    /* 0x108 */ float wingPivotOffset;
    /* Wing open blend time, hold-open time added to wingOpenTime on command 0x16, and close blend
     * time (all seconds). */
    /* 0x10C */ float wingOpenTime;
    /* 0x110 */ float wingHoldTime;
    /* 0x114 */ float wingCloseTime;
};
CHECK_SIZEOF(UnkDevilDoomParams_8030C86C, 0x118);

/* The place of one bit of a bit group (placeholder name): DevilDoomCtrlUnit_Bit moves its bit to
 * m_position in its group's frame and turns it by m_rotation. The member names are inferred from
 * the bit and control units in DevilDoomCtrlUnit_Bit.cpp. Its constructor (0x8030C868) does
 * nothing, but the original passes it to __construct_array, so the type has a constructor of its
 * own. */
struct UnkDevilDoomSubEntry_8030C868 {
    UnkDevilDoomSubEntry_8030C868() {}

    /* 0x00 */ Vector3 m_position;
    /* Angles in radians about x, y and z. */
    /* 0x0C */ Vector3 m_rotation;
    /* Goes from 0 to 1 as the bit moves from where it was to m_position. */
    /* 0x18 */ float m_blend;
    /* Set while the bit must not fire. */
    /* 0x1C */ u8 m_hold;
    /* Set when the bit has fired its following laser and gone. */
    /* 0x1D */ u8 m_done;
    /* Set while the bit exists. */
    /* 0x1E */ u8 m_active;
    /* Set to call the bit back from its attack. */
    /* 0x1F */ u8 m_recall;
};
CHECK_SIZEOF(UnkDevilDoomSubEntry_8030C868, 0x20);

/* A group of eight bits (placeholder name), one of the three at DevilDoomVarParam::m_bitGroups:
 * a frame that DevilDoomCtrlUnit_BitGroupControl turns and moves around the boss, and the places of
 * its bits. The member names are inferred like those above. Its constructor (0x8030C820) only
 * constructs the eight places. */
struct UnkDevilDoomEntry_8030C820 {
    /* The frame's offset from the boss. */
    /* 0x00 */ Vector3 m_position;
    /* Angles in radians about x, y and z. */
    /* 0x0C */ Vector3 m_rotation;
    /* 0x18 */ Vector3 m_scale;
    /* 0x24 */ Matrix34 m_matrix;
    /* Goes from 0 to 1 as the frame moves from where it was to the values above. */
    /* 0x54 */ float m_blend;
    /* Set while the group's bits must not fire. */
    /* 0x58 */ u8 m_hold;
    /* 0x5C */ UnkDevilDoomSubEntry_8030C868 m_slots[8];
};
CHECK_SIZEOF(UnkDevilDoomEntry_8030C820, 0x15C);

/* A link of one of DevilDoomVarParam's two lists of psycho objects (placeholder name), the member
 * at 0x10 of DevilDoomCtrlUnit_PsychoObject. The object's constructor appends the link to a list,
 * DevilDoomCtrlUnit_PsychoObjectControl's Update moves the links to the two lists in turns, and
 * the object unlinks itself when it is thrown and when it is destroyed. The member names are
 * inferred: DevilDoomCtrlUnit_PsychoObjectControl::ArrangeObjects spaces the objects of a list
 * by m_angle, the size of each object's kind (m_kind) in degrees, and the object's Update
 * switches on m_state, which the control sets. */
struct UnkPsychoObjectLink_80323BDC {
    /* Values of m_state (names inferred from DevilDoomCtrlUnit_PsychoObject and
     * DevilDoomCtrlUnit_PsychoObjectControl). An enum type: one byte in the PS2 release
     * (SLUS-21261: lbu at 0x62DB3C), four bytes on GameCube. */
    enum State {
        STATE_SPAWN = 0,
        STATE_ORBIT = 1,
        STATE_WINDUP = 2,
        STATE_THROW = 3,
        STATE_FLYING = 4,
        STATE_FALL = 5,
        STATE_BREAK = 6
    };

    /* 0x00 */ float m_angle;
    /* 0x04 */ s32 m_kind;
    /* 0x08 */ State m_state;
    /* 0x0C */ UnkPsychoObjectLink_80323BDC *m_next;
    /* 0x10 */ UnkPsychoObjectLink_80323BDC *m_previous;
};
CHECK_SIZEOF(UnkPsychoObjectLink_80323BDC, 0x14);

/* DevilDoomVarParam (class name from RTTI, with BossVarParam as its only base): the variables of
 * the DEVIL_DOOM boss. Member names other than placeholders are inferred from their uses across the
 * DEVIL_DOOM control and mode units and shared boss VarParam conventions. */
struct DevilDoomVarParam : public BossVarParam {
    /* Active attack phase in m_attackPhase and last attack family started in m_lastAttackType
     * (names inferred from DevilDoomModeCtrlUnit, DevilDoomCtrlUnit_Bit and
     * DevilDoomCtrlUnit_PsychoObject). An enum type: one byte in the PS2 release (SLUS-21261:
     * lbu at 0x61D364, 0x61D458 and 0x634C54; sb at 0x61D394 and 0x61D3AC), four bytes on
     * GameCube. */
    enum AttackPhase { ATTACK_PHASE_NONE = 0, ATTACK_PHASE_PSYCHO = 1, ATTACK_PHASE_BIT = 2 };

    /* Active bit attack pattern in m_bitPattern (names inferred from DevilDoomModeCtrlUnit and
     * DevilDoomCtrlUnit_Bit). An enum type: one byte in the PS2 release (SLUS-21261: lbu at
     * 0x634C80), four bytes on GameCube. */
    enum BitPattern {
        BIT_PATTERN_IDLE = 0,
        BIT_PATTERN_1 = 1,
        BIT_PATTERN_2 = 2,
        BIT_PATTERN_3 = 3,
        BIT_PATTERN_FINISHING = 4
    };

    DevilDoomVarParam() {
        m_charInfo = boost::shared_ptr<BossCharInfo>(new BossCharInfo(CharInfo::ID_DEVIL_DOOM));
        field_0x24 = 0.0f;
        field_0x48 = g_zeroVector;
        m_turnStopped = 1;
        m_targetFixed = 0;
        m_turnSpeed = 0.0f;
        m_motionAttribute = 0;
        m_firstHitCameraPlayed = 0;
        m_motionMirrored = false;
        m_eyeMirrored = false;
        m_eyeOpen[0] = 1;
        m_eyeOpen[1] = 0;
        m_secondThrowMotion = 0;
        m_eyeTrackEnabled = 1;
        m_neckTrackEnabled = 1;
        m_warpForPsycho = 0;
        m_wingsEnabled = 0;
        m_eyeAngles[0] = 0.0f;
        m_eyeAngles[1] = g_pi;
        m_attackPhase = ATTACK_PHASE_NONE;
        m_psychoTimer = 0.0f;
        m_psychoObjects[1] = 0;
        m_psychoObjects[0] = 0;
        m_bitPattern = BIT_PATTERN_IDLE;
        m_bitAppearTimer = 0.0f;
    }
    virtual ~DevilDoomVarParam() {}

    /* 0x074 */ UnkDevilDoomParams_8030C86C m_params;
    /* Nonzero stops DevilDoomCtrlUnit_Move from turning the boss and zeroes m_turnSpeed. */
    /* 0x18C */ u8 m_turnStopped;
    /* Nonzero prevents GetStatus from copying player position into m_targetPosition (stays 0). */
    /* 0x18D */ u8 m_targetFixed;
    /* Set by the first GET_ATK after starting camera motion 16 so later GET_ATK skips it. */
    /* 0x18E */ u8 m_firstHitCameraPlayed;
    /* The mode units toggle the next two with !, whose result the original stores without masking
     * it to a byte (cntlzw and srwi), as for a bool. m_motionMirrored controls ST_MTN_FLG_MIRROR
     * on body motions, +/-pi/2 facing offset, ATK_FIRE node, and wing side; m_eyeMirrored toggles
     * on eye transfer and mirrors DoomsEye and CalcWingAngle. */
    /* 0x18F */ bool m_motionMirrored;
    /* 0x190 */ bool m_eyeMirrored;
    /* Open/vulnerable flags for the right ([0], node 0x403) and left ([1], node 0x3F9) eyes. */
    /* 0x191 */ u8 m_eyeOpen[2];
    /* Selects ATK_PSYCHO_THROW's motion (set: 9, clear: 8), toggled on each throw. */
    /* 0x193 */ u8 m_secondThrowMotion;
    /* Nonzero blends AdjustEye / AdjustNeck toward full tracking weight; 0 blends back to 0. */
    /* 0x194 */ u8 m_eyeTrackEnabled;
    /* 0x195 */ u8 m_neckTrackEnabled;
    /* Set by PsychoObjectControl::ArrangeObjects while a category 2 or 3 object remains. */
    /* 0x196 */ u8 m_psychoHasThrowable;
    /* One-shot flags from ATK_PSYCHO_THROW to PsychoObjectControl to spin up and launch objects. */
    /* 0x197 */ u8 m_psychoSelectRequest;
    /* 0x198 */ u8 m_psychoThrowRequest;
    /* Set by ATK_PSYCHO_PREPARE before CHAOS_CONTROL so CHAOS_CONTROL returns to
     * MODE_ATK_PSYCHO_PREPARE. */
    /* 0x199 */ u8 m_warpForPsycho;
    /* While 0, WingControl::Update zeroes m_openTimers for wings with remaining health. */
    /* 0x19A */ u8 m_wingsEnabled;
    /* Active attack phase. */
    /* 0x19C */ AttackPhase m_attackPhase;
    /* Last attack family started: ATK_PSYCHO_PREPARE sets ATTACK_PHASE_PSYCHO and ATK_BIT1..3 set
     * ATTACK_PHASE_BIT; WAIT reads it to choose the next attack and picks either at random while
     * it is neither. */
    /* 0x1A0 */ AttackPhase m_lastAttackType;
    /* Remaining psycho-attack phase timer and cooldown before the next ATK_PSYCHO_THROW (sec). */
    /* 0x1A4 */ float m_psychoTimer;
    /* 0x1A8 */ float m_psychoThrowTimer;
    /* Current health ratio (field_0x24 / field_0x8) and clamped quarter index 0..3 (row in
     * s_objectCounts; signedness inferred). */
    /* 0x1AC */ float m_healthRatio;
    /* 0x1B0 */ s32 m_healthQuarter;
    /* Remaining fraction of 600s battle time ((600 - field_0x28) / 600) and clamped quarter 0..3
     * (m_remainingTimeQuarter is computed in GetStatus::Update, not read elsewhere; signedness
     * inferred). */
    /* 0x1B4 */ float m_remainingTimeRatio;
    /* 0x1B8 */ s32 m_remainingTimeQuarter;
    /* Zeroed in DevilDoom::Init; not read elsewhere. */
    /* 0x1BC */ Vector3 field_0x1BC;
    /* Unsmoothed player position copied in GetStatus::Update. */
    /* 0x1C8 */ Vector3 m_playerPosition;
    /* Rate-limited target position following m_playerPosition at m_params.targetFollowSpeed. */
    /* 0x1D4 */ Vector3 m_targetPosition;
    /* Previous followed position used to clamp step length in GetStatus::Update. */
    /* 0x1E0 */ Vector3 m_previousTargetPosition;
    /* Active facing yaw (m_rotation.y +/- pi/2 wrapped to [-pi, pi]). */
    /* 0x1EC */ float m_facingYaw;
    /* Yaw angle from boss to m_targetPosition (radians). */
    /* 0x1F0 */ float m_targetAngle;
    /* Horizontal XZ distance from boss to m_targetPosition. */
    /* 0x1F4 */ float m_targetDistance;
    /* Wrapped m_targetAngle - m_facingYaw in [-pi, pi] from GetStatus/INVERSE. */
    /* 0x1F8 */ float m_targetYawDelta;
    /* Wrapped m_targetAngle - m_facingYaw after Move::Update turns (not read elsewhere). */
    /* 0x1FC */ float m_remainingTurn;
    /* Yaw turn rate (rad/sec) applied in Move::Update. */
    /* 0x200 */ float m_turnSpeed;
    /* Closing angle of each eye in radians, 0 (open) to pi (closed). */
    /* 0x204 */ float m_eyeAngles[2];
    /* The heads of the two lists of psycho objects (name inferred). */
    /* 0x20C */ UnkPsychoObjectLink_80323BDC *m_psychoObjects[2];
    /* The three groups of bits (name inferred). */
    /* 0x214 */ UnkDevilDoomEntry_8030C820 m_bitGroups[3];
    /* Active bit attack pattern. */
    /* 0x628 */ BitPattern m_bitPattern;
    /* Cooldown timers (seconds) for bit appearance and ATK_FIRE, decremented in GetStatus. */
    /* 0x62C */ float m_bitAppearTimer;
    /* 0x630 */ float m_fireBreathTimer;
    /* Payload of motion event 0x5000 (DevilDoomCtrlUnit_CheckMotionAttribute::OnMotionEvent); mode
     * units test and clear it. */
    /* 0x634 */ UnkMotionEventPayload_802A5A20 *m_motionAttribute;
};
CHECK_SIZEOF(DevilDoomVarParam, 0x638);

#endif
