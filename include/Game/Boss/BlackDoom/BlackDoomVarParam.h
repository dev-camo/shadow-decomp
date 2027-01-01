#ifndef GAME_BOSS_BLACKDOOM_BLACKDOOMVARPARAM_H
#define GAME_BOSS_BLACKDOOM_BLACKDOOMVARPARAM_H

#include "Game/Boss/BossCharInfo.h"
#include "Game/Boss/BossVarParam.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

struct EnemyMotionAttribute;

/* The constructor and destructor of BlackDoomVarParam are inline; the linker keeps the copies in
 * the BLACK_DOOM unit (constructor 0x802835B8, destructor 0x80282E24). */

/* The 0x7C-byte block of tuning parameters at 0x74 of BlackDoomVarParam (struct and member names
 * inferred from their uses across the Black Doom units unless left as placeholders). */
struct BlackDoomParams {
    BlackDoomParams() {
        moveAcceleration = 100.0f;
        moveDrag = 1.2f;
        waypointOrbitRadius = 100.0f;
        field_0xC = 20.0f;
        turnSpeed = 120.0f;
        waitTime = 5.0f;
        hitInvincibleTime = 0.5f;
        heroGaugePerDamage = 500;
        maxComboHits = 3;
        cameraDisableDist = 80.0f;
        targetFollowSpeed = 280.0f;
        maxComboDamage = 10.0f;
        maxComboTime = 5.0f;
        recentDamageThreshold = 10.0f;
        recentDamageResetTime = 30.0f;
        verticalMoveSpeed = 50.0f;
        diskThrowRewindFrames = 60.0f;
        diskThrowMaxBlendFrames = 30.0f;
        diskSpeed = 300.0f;
        diskMaxGroundTravel = 70.0f;
        meteorDropInterval = 0.3f;
        meteorSpeed = 300.0f;
        boomerangSpeed = 400.0f;
        field_0x5C = 1.0f;
        field_0x60 = 100.0f;
        boomerangLifetime = 2.0f;
        alterEgoCountOverride = -1;
        alterEgoFadeTime = 1.0f;
        alterEgoMaxAlpha = 0.2f;
        alterEgoSpacing = 10.0f;
        attackSelectWait = 2.0f;
    }

    /* Forward acceleration stored in m_moveAcceleration by WAIT, ATK_READY and MOVETEST. */
    /* 0x00 */ float moveAcceleration;
    /* Linear damping factor subtracted from m_moveAcceleration as m_moveSpeed * moveDrag. */
    /* 0x04 */ float moveDrag;
    /* Radius of the circular orbit around each arena waypoint in BlackDoomCtrlUnit_Move. */
    /* 0x08 */ float waypointOrbitRadius;
    /* Unread in retail code. */
    /* 0x0C */ float field_0xC;
    /* Yaw turn speed in degrees per second for Black Doom and its alter egos. */
    /* 0x10 */ float turnSpeed;
    /* Base duration of BlackDoomModeCtrlUnit_WAIT before requesting ATK_READY (scaled by
     * m_damageWaitScale and m_healthWaitScale). */
    /* 0x14 */ float waitTime;
    /* Duration above which BlackDoomModeCtrlUnit_GET_ATK clears BossVarParam::m_damageDisabled
     * (while m_comboDamage and m_sinceAttackTime stay within their limits). */
    /* 0x18 */ float hitInvincibleTime;
    /* Hero gauge points added per unit of damage taken in AttackCallback::OnDamage. */
    /* 0x1C */ s32 heroGaugePerDamage;
    /* Hit count (m_comboHits) at or above which GET_COMBO retreats to MODE_WAIT. */
    /* 0x20 */ s32 maxComboHits;
    /* Horizontal distance below which FixLookCharCamera disables itself when m_playerPosition is
     * below Black Doom. */
    /* 0x24 */ float cameraDisableDist;
    /* Maximum speed at which m_targetPosition chases the player's position. */
    /* 0x28 */ float targetFollowSpeed;
    /* Combo damage (m_comboDamage) above which GET_COMBO retreats and GET_ATK holds
     * m_damageDisabled. */
    /* 0x2C */ float maxComboDamage;
    /* Elapsed time since the last attack (m_sinceAttackTime) above which GET_COMBO retreats and
     * GET_ATK holds m_damageDisabled. */
    /* 0x30 */ float maxComboTime;
    /* Recent damage (m_recentDamage) above which WAIT uses 0.9x wait scale and Move descends. */
    /* 0x34 */ float recentDamageThreshold;
    /* Elapsed time (m_recentDamageTimer) above which m_recentDamage resets to 0. */
    /* 0x38 */ float recentDamageResetTime;
    /* Vertical ascent/descent speed in BlackDoomCtrlUnit_Move. */
    /* 0x3C */ float verticalMoveSpeed;
    /* Frames subtracted from currentFrame when looping the disk throw motion (also used as the
     * requested blend duration before clamping to diskThrowMaxBlendFrames). */
    /* 0x40 */ float diskThrowRewindFrames;
    /* Maximum blend frame count when looping the disk throw motion. */
    /* 0x44 */ float diskThrowMaxBlendFrames;
    /* Launch speed of BlackDoomCtrlUnit_Disk projectiles. */
    /* 0x48 */ float diskSpeed;
    /* Maximum travel distance after landing before BlackDoomCtrlUnit_Disk ends. */
    /* 0x4C */ float diskMaxGroundTravel;
    /* Seconds between consecutive meteor drops in ATK_METEOR and AlterEgo. */
    /* 0x50 */ float meteorDropInterval;
    /* Launch speed of BlackDoomCtrlUnit_Meteor projectiles. */
    /* 0x54 */ float meteorSpeed;
    /* Launch speed of BlackDoomCtrlUnit_Boomerang projectiles. */
    /* 0x58 */ float boomerangSpeed;
    /* Unread in retail code. */
    /* 0x5C */ float field_0x5C;
    /* Unread in retail code. */
    /* 0x60 */ float field_0x60;
    /* Maximum lifetime in seconds of BlackDoomCtrlUnit_Boomerang before ending. */
    /* 0x64 */ float boomerangLifetime;
    /* When >= 0, overrides m_targetAlterEgoCount in ATK_READY (instead of choosing it from
     * remaining health) and in MOVETEST (which otherwise leaves m_targetAlterEgoCount
     * unchanged). */
    /* 0x68 */ s32 alterEgoCountOverride;
    /* Fade-in and fade-out duration in seconds for alter ego clumps. */
    /* 0x6C */ float alterEgoFadeTime;
    /* Target alpha for fully faded-in alter ego clumps. */
    /* 0x70 */ float alterEgoMaxAlpha;
    /* Spacing distance between consecutive alter egos (and between slot 0 and the boss). */
    /* 0x74 */ float alterEgoSpacing;
    /* Default wait time loaded into m_attackWait in ATK_READY when alterEgoCountOverride < 0
     * (except when health <= 25% and m_targetAlterEgoCount > 6). */
    /* 0x78 */ float attackSelectWait;
};
CHECK_SIZEOF(BlackDoomParams, 0x7C);

/* A slot of BlackDoomVarParam::m_alterEgos (struct, member and state names inferred).
 * BlackDoomCtrlUnit_AlterEgo's constructor (0x802C0B2C) claims the next free slot, zeroes m_state
 * and field_0x4, and copies the boss's position and yaw. The implicit constructor does nothing
 * (Vector3's is empty); the linker keeps its copy at 0x802838A0. */
struct BlackDoomAlterEgoSlot {
    /* Values stored in m_state (names inferred from BlackDoomCtrlUnit_AlterEgo::Update; type
     * inferred). The GameCube builds access four bytes, the PS2 release (SLUS-21261) one (lbu at
     * 0x5A1A2C and 0x5A1A60; sb at 0x5A1A74, 0x5A1ADC and 0x5A1BAC). */
    enum State {
        STATE_IDLE = 0,
        STATE_SPAWN = 1,
        STATE_WAIT_SPACING = 2,
        STATE_FADE_IN = 3,
        STATE_FOLLOW = 4,
        STATE_ATK_DISK = 5,
        STATE_ATK_METEOR = 6,
        STATE_ATK_BOOMERANG = 7,
        STATE_FADE_OUT = 8,
        STATE_WAIT_PREV_IDLE = 9
    };

    /* 0x00 */ State m_state;
    /* Cleared by AlterEgo's constructor; unread afterwards. */
    /* 0x04 */ u8 field_0x4;
    /* 0x08 */ Vector3 m_position;
    /* 0x14 */ float m_yaw;
};
CHECK_SIZEOF_GC(BlackDoomAlterEgoSlot, 0x18);

/* BlackDoomVarParam (class name from RTTI; base BossVarParam): the variables of the BLACK_DOOM
 * boss. Member names are inferred from their uses across the Black Doom units. */
struct BlackDoomVarParam : public BossVarParam {
    BlackDoomVarParam() {
        m_charInfo = boost::shared_ptr<BossCharInfo>(new BossCharInfo(CharInfo::ID_BLACK_DOOM));
        m_hp = 0.0f;
        m_modelOffset = g_zeroVector;
        m_playerOnGround = 0;
        m_moveStopped = 0;
        m_turnStopped = 0;
        m_targetFixed = 0;
        m_moveAcceleration = 0.0f;
        m_moveSpeed = 0.0f;
        m_turnSpeed = 0.0f;
        m_comboHits = 0;
        m_comboDamage = 0.0f;
        m_motionAttribute = 0;
        m_previousWaypoint = -1;
        m_nextWaypoint = -1;
        m_orbitWaypoint = -1;
        m_orbitDir = 0;
        m_attackUsed[2] = 1;
        m_attackUsed[1] = 1;
        m_attackUsed[0] = 1;
        m_recentDamage = 0.0f;
        m_damageWaitScale = 1.0f;
        m_healthWaitScale = 1.0f;
        m_targetAlterEgoCount = 0;
        m_activeAlterEgoCount = 0;
        m_alterEgoCount = 0;
    }
    virtual ~BlackDoomVarParam() {}

    /* The number of alter egos (name inferred). BlackDoom::Init creates this many, and the alter
     * ego's constructor compares m_alterEgoCount with it before it takes a slot. Both read it
     * through the object: MWCC then loads the value (USA (GUPE8P) 0x80283040 and 0x802C0BE0) and
     * emits the weak object after the type names in .sdata2 (0x805F81E8). It folds the qualified
     * name BlackDoomVarParam::kAlterEgoLimit into a constant instead. */
    static const int kAlterEgoLimit = 10;

    /* 0x074 */ BlackDoomParams m_params;
    /* Starting position copied from m_charInfo->m_position in BlackDoom::Init; used as the Y
     * reference for hovering height bounds and boomerang/disk heights. */
    /* 0x0F0 */ Vector3 m_homePosition;
    /* Wrapped difference m_targetAngle - m_charInfo->m_rotation.y computed at the end of
     * Move::Update; unread afterwards. */
    /* 0x0FC */ float m_remainingTurn;
    /* Nonzero disables waypoint movement in Move::Update and zeroes m_moveSpeed. */
    /* 0x100 */ u8 m_moveStopped;
    /* Nonzero disables yaw turning in Move::Update and zeroes m_turnSpeed. */
    /* 0x101 */ u8 m_turnStopped;
    /* Cleared in the constructor and never set nonzero; when nonzero, GetStatus::Update leaves
     * m_targetPosition unchanged instead of copying playerInfo->m_position. */
    /* 0x102 */ u8 m_targetFixed;
    /* Forward acceleration applied in Move::Update (m_params.moveAcceleration when moving, 0 when
     * coasting/stopped). */
    /* 0x104 */ float m_moveAcceleration;
    /* Current horizontal speed along the waypoint path in Move::Update. */
    /* 0x108 */ float m_moveSpeed;
    /* Index (0-3) of the waypoint currently being orbited, or -1 while approaching
     * m_nextWaypoint. */
    /* 0x10C */ s32 m_orbitWaypoint;
    /* Index (0-3) of the next waypoint to approach, or -1 before the first random choice. */
    /* 0x110 */ s32 m_nextWaypoint;
    /* Index (0-3) of the previously orbited waypoint (excluded from the next pick), or -1. */
    /* 0x114 */ s32 m_previousWaypoint;
    /* Orbit turn sign (-1 or +1; 0 before the first random choice). */
    /* 0x118 */ s32 m_orbitDir;
    /* Current polar angle around the active waypoint in radians. */
    /* 0x11C */ float m_orbitAngle;
    /* Signed yaw turn rate in radians per second applied in Move::Update. */
    /* 0x120 */ float m_turnSpeed;
    /* Rate-limited player position (chasing playerInfo->m_position at m_params.targetFollowSpeed)
     * used for turning and aiming attacks. */
    /* 0x124 */ Vector3 m_targetPosition;
    /* Previous update's m_targetPosition, used to limit step length in GetStatus::Update. */
    /* 0x130 */ Vector3 m_previousTargetPosition;
    /* Unsmoothed player position copied in GetStatus::Update; read by FixLookCharCamera, Disk
     * and Boomerang. */
    /* 0x13C */ Vector3 m_playerPosition;
    /* Horizontal distance from the boss to m_targetPosition computed in GetStatus::Update;
     * unread afterwards. */
    /* 0x148 */ float m_targetDistance;
    /* Yaw angle toward m_targetPosition computed in GetStatus::Update. */
    /* 0x14C */ float m_targetAngle;
    /* 1 when IsPlayerOnGround(playerInfo) is true in GetStatus::Update, else 0; unread
     * afterwards. */
    /* 0x150 */ u8 m_playerOnGround;
    /* Damage accumulated since entering ATK_READY; compared against m_params.maxComboDamage. */
    /* 0x154 */ float m_comboDamage;
    /* Time elapsed since the last attack mode ended; compared against m_params.maxComboTime. */
    /* 0x158 */ float m_sinceAttackTime;
    /* Number of GET_ATK entries since entering WAIT; compared against m_params.maxComboHits. */
    /* 0x15C */ s32 m_comboHits;
    /* Recent damage accumulated until m_recentDamageTimer exceeds m_params.recentDamageResetTime;
     * when above m_params.recentDamageThreshold, sets m_damageWaitScale to 0.9f and lowers Y. */
    /* 0x160 */ float m_recentDamage;
    /* Seconds elapsed while m_recentDamage stays above m_params.recentDamageThreshold (reset to 0
     * whenever m_recentDamage is at or below that threshold). */
    /* 0x164 */ float m_recentDamageTimer;
    /* WAIT duration multiplier from m_recentDamage (0.9f when above threshold, else 1.0f). */
    /* 0x168 */ float m_damageWaitScale;
    /* WAIT duration multiplier from remaining health (1.0f, 0.85f at <= 50%, 0.7f at <= 25%). */
    /* 0x16C */ float m_healthWaitScale;
    /* One flag per attack of BlackDoomModeCtrlUnit_ATK_READY (disk, meteor and boomerang, in that
     * order), set when the attack is chosen. ATK_READY chooses among the clear ones and clears all
     * three when every one is set; the constructor sets them, so the first choice clears them. */
    /* 0x170 */ u8 m_attackUsed[3];
    /* Boss position saved at the start of Move::Update; unread afterwards. */
    /* 0x174 */ Vector3 m_previousPosition;
    /* Boss yaw saved at the start of Move::Update; unread afterwards. */
    /* 0x180 */ float m_previousYaw;
    /* The number of slots of m_alterEgos in use (name inferred): each BlackDoomCtrlUnit_AlterEgo
     * constructor takes the next one while fewer than kAlterEgoLimit are in use. */
    /* 0x184 */ s32 m_alterEgoCount;
    /* Number of alter egos currently faded in (incremented on STATE_FADE_IN -> STATE_FOLLOW,
     * decremented on STATE_WAIT_PREV_IDLE -> STATE_IDLE). */
    /* 0x188 */ s32 m_activeAlterEgoCount;
    /* Target number of alter egos to spawn for the current attack cycle. */
    /* 0x18C */ s32 m_targetAlterEgoCount;
    /* Wait duration in BlackDoomModeCtrlUnit_ATK_READY::STATE_SELECT_ATTACK before choosing an
     * attack (shortened by 0.2f after each attack the boss runs itself). */
    /* 0x190 */ float m_attackWait;
    /* One slot per alter ego (name inferred). */
    /* 0x194 */ BlackDoomAlterEgoSlot m_alterEgos[kAlterEgoLimit];
    /* The payload of MOTION_EVENT_ATTRIBUTE, stored by BlackDoomCtrlUnit_CheckMotionAttribute
     * (matches EggMecaVarParam::m_motionAttribute). */
    /* 0x284 */ const EnemyMotionAttribute *m_motionAttribute;
};
CHECK_SIZEOF_GC(BlackDoomVarParam, 0x288);

#endif
