#ifndef GAME_ENEMY_ENEMYMOTIONEVENTARG_H
#define GAME_ENEMY_ENEMYMOTIONEVENTARG_H

#include "Game/Motion/MotionEventId.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* EnemyMotion passes an event ID and its payload to the callback by non-const
 * reference. EnemyDispCommon and EggLastMech both bind handlers whose RTTI names
 * contain EnemyMotionEventArg &. A typedef would name the underlying type there.
 *
 * Only the accessed prefix is known. EnemyMotion::Update stores the halfword and
 * pointer at offsets 0 and 4 (USA 0x801A4A04 and 0x801A4A0C). Four unused bytes
 * follow this copy on the stack before the saved registers. The size check covers
 * the known fields only. Their names follow Player::MotionEventArgs. */
struct EnemyMotionEventArg {
    EnemyMotionEventArg(u16 id, void *data) : eventId(id), payload(data) {}

    /* 0x0 */ u16 eventId; /* MotionEventId */
    /* 0x4 */ void *payload;
};
CHECK_SIZEOF(EnemyMotionEventArg, 0x8);

/* MOTION_EVENT_ATTRIBUTE in the enemy motion files (names inferred). The parameter depends on the
 * handler. During an attack, GunBigfoot checks the weapon type and EggLastMech selects a launch
 * point. Kind 1 lights a point for Black Doom but creates a shock wave for Egg Mecha. */
struct EnemyMotionAttribute {
    enum Kind { ATTACK = 2 };

    /* 0x0 */ s32 kind;
    /* 0x4 */ s32 parameter;
};
CHECK_SIZEOF(EnemyMotionAttribute, 0x8);

/* MOTION_EVENT_SOUND_FRAME carries a number local to the boss (names inferred). For example, 46
 * plays a voice for Black Bull and a footstep for Egg Mecha. The handlers read only this word of
 * the eight-byte record. */
struct EnemySoundEvent {
    /* 0x0 */ s32 number;
};
CHECK_SIZEOF(EnemySoundEvent, 0x4);

/* The first two words of MOTION_EVENT_ATTACK_WINDOW (names inferred). Diablon selects a group of
 * colliders. BkChaos passes the second word to EnemyAttack as the attack ID. The size check covers
 * just this prefix of the 16-byte payload. */
struct EnemyAttackWindow {
    /* 0x0 */ s32 group;
    /* 0x4 */ s32 id;
};
CHECK_SIZEOF(EnemyAttackWindow, 0x8);

/* MOTION_EVENT_DISPLAY_FRAME and MOTION_EVENT_DISPLAY_WINDOW have two words in the enemy motion
 * files. The handlers read only the first. The second is always zero in these files. The names are
 * inferred from the clips and the handlers. Only the handlers identify the soldier's stumble and
 * GunRobot's footstep. Black Bull has a window with ID 0 but ignores it. The size check covers the
 * first word. */
struct EnemyDisplayEvent {
    enum Id {
        GUN_SOLDIER_STUMBLE = 0,
        GUN_SOLDIER_FOOTSTEP = 1,
        GUN_SOLDIER_LANDING = 2,
        BK_FOOTSTEP = 3,
        BK_LANDING = 4,
        BK_WORM_APPEAR = 5,
        BK_WING_SMALL_FLAP = 6,
        BK_SWORD_SWISH = 7,
        BK_WING_LARGE_AIR_CUTTER = 8,
        BK_WORM_SHOOT = 9,
        BK_WORM_MOVE = 10,
        EGG_FOOTSTEP = 11,
        EGG_LANDING = 12,
        GUN_ROBOT_FOOTSTEP = 13,
        GUN_ROBOT_LANDING = 14,
        BK_WING_LARGE_FLAP = 15,
        GUN_BIGFOOT_STARTUP = 16,
        GUN_BIGFOOT_FOOTSTEP = 17,
        GUN_BIGFOOT_LANDING = 18,
        BK_WORM_CHARGE = 19,
        BK_WORM_LOCKON = 20,
        BK_GIANT_LANDING = 21,
        BK_GIANT_FOOTSTEP = 22,
        BK_GIANT_BRANDISH = 23,
        BK_GIANT_DROP = 24,
        GUN_ROBOT_DASH = 25,
        GUN_BIGFOOT_HOVER = 26,
        BK_NINJA_LANDING = 27,
        BK_CHAOS_ATTACK = 28,
        DIABLON_DAMAGE = 29,
        DIABLON_WIPE_0 = 30,
        DIABLON_WIPE_1 = 31,
        DIABLON_WIPE_2 = 32,
        BOSS_END_VIBRATION = 33,
        EGG_PAWN_DASH = 34,
        EGG_PAWN_SPEAR = 35,
        EGG_LAST_MECH_START = 36
    };

    /* 0x00 */ int id;
};
CHECK_SIZEOF(EnemyDisplayEvent, 0x4);

#endif
