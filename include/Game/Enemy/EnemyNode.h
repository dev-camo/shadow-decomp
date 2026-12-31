#ifndef GAME_ENEMY_ENEMYNODE_H
#define GAME_ENEMY_ENEMYNODE_H

/* The motion and model code looks up nodes by ID. Each skeleton has its own numbering. These
 * names are inferred from the node names in the .BON files and from how the enemies use them.
 * The same IDs occur in the models and in the collision ranges that follow the bones. */

/* SOLDIERGUN.BON. The node named Root lies under loc_Soldier. */
namespace GunSoldierNode {
enum Id { RIGHT_HAND = 24, LEFT_HAND = 28, HEAD = 30, ROOT = 40 };
} // namespace GunSoldierNode

/* BEETLEBOMB.BON and BEETLEGOLD.BON both start with beetlebomb. */
namespace GunBeetleNode {
enum Id { ROOT = 1000, BODY = 2000, BOMB = 3000 };
} // namespace GunBeetleNode

/* BIGFOOTA.BON and BIGFOOTB.BON. The gun turns at rot_mgun and fires from pos_mgun_eff.
 * Only type B has locator1 through locator8 (3280 through 3287) for the missiles. */
namespace GunBigfootNode {
enum Id {
    BODY = 3201,
    GUN_PIVOT = 3230,
    MUZZLE = 3231,
    FIRST_LAUNCHER = 3280,
    HOMING_TARGET = 9000 /* pos_hormingat */
};
} // namespace GunBigfootNode

/* GUNROBOA.BON and GUNROBOB.BON */
namespace GunRobotNode {
enum Id { CHEST = 10, LEFT_UPPER_ARM = 25, HEAD = 30, WEAPON = 3401 };
} // namespace GunRobotNode

/* GIANTBK.BON */
namespace BkGiantNode {
enum Id { BODY = 10, LEFT_HAND = 28, HEAD = 30 };
} // namespace BkGiantNode

/* SOLDIERBK.BON */
namespace BkSoldierNode {
enum Id { BODY = 10, RIGHT_UPPER_ARM = 21, RIGHT_HAND = 24, LEFT_HAND = 28 };
} // namespace BkSoldierNode

/* WINGBKLARGE.BON */
namespace BkWingLargeNode {
enum Id { BODY = 3151 };
} // namespace BkWingLargeNode

/* WINGBKSMALL.BON */
namespace BkWingSmallNode {
enum Id { BODY = 4101 };
} // namespace BkWingSmallNode

/* BKWORM.BON, BKWORM6.BON and BKWORMBIG.BON. Only BKWORM6 has the second set of shooters. */
namespace BkWormNode {
enum Id {
    HEAD = 3007,
    SHOOTER_LEFT = 3020,
    SHOOTER_RIGHT = 3021,
    SHOOTER_DOWN = 3022,
    SHOOTER_LEFT_1 = 3030,
    SHOOTER_RIGHT_1 = 3031,
    SHOOTER_DOWN_1 = 3032
};
} // namespace BkWormNode

/* BKLARVA.BON */
namespace BkLarvaNode {
enum Id { BODY = 10, ROOT = 2000 };
} // namespace BkLarvaNode

/* CHAOS.BON. The head and the waist are on separate branches under fudou. The waist carries
 * pos_head, which gives the head its position. */
namespace BkChaosNode {
enum Id {
    HEAD_POSITION = 3000, /* pos_head */
    HEAD_ROOT = 4000,     /* chaoshead */
    HEAD = 5000,
    WAIST = 6003,     /* kosi */
    LEFT_ARM = 6004,  /* lude */
    RIGHT_ARM = 6006, /* rude */
    LEFT_TIP = 6010,  /* lsaki */
    RIGHT_TIP = 6020, /* rsaki */
    ROOT = 8000       /* fudou */
};
} // namespace BkChaosNode

/* NINJABK.BON */
namespace BkNinjaNode {
enum Id { BODY = 10, RIGHT_UPPER_ARM = 21, RIGHT_HAND = 24, HEAD = 30 };
} // namespace BkNinjaNode

/* PAWN.BON */
namespace EggPawnNode {
enum Id { CHEST = 10, WEAPON = 3401, SHIELD = 3402 };
} // namespace EggPawnNode

/* EGGHORROR.BON. The bombs hang from locator1, locator2 and locator3. */
namespace EggPierrotNode {
enum Id { CHEST = 10, BOMB_1 = 3000, BOMB_2 = 4000, BOMB_3 = 5000 };
} // namespace EggPierrotNode

/* SHADOW.BON. The node sh_root and the eight missile muzzles (joint1 to joint8) are siblings
 * under shadow. The muzzle IDs run from 1000 to 8000 in steps of 1000. */
namespace EggShadowAndroidNode {
enum Id { SH_ROOT = 1, CHEST = 10, FIRST_MUZZLE = 1000 };
const unsigned int MUZZLE_STRIDE = 1000;
} // namespace EggShadowAndroidNode

/* Frames of separate models. These IDs come from the .DFF files. */

/* The second shield part attaches to the child of frame 9028 in BKSHIELD0.DFF. */
namespace BkSoldierShieldNode {
enum Id { ATTACHMENT = 9029 };
} // namespace BkSoldierShieldNode

/* CHIBI.DFF has one frame under the clump root. The eye and drop attach to it. */
namespace BkChibiChaosNode {
enum Id { BODY = 2000 };
} // namespace BkChibiChaosNode

/* PIERROBALL.DFF, BUSOUIRONBALL.DFF and HORRORPUMPKIN.DFF have the same frame under the root. */
namespace PierrotBallNode {
enum Id { BALL = 3000 };
} // namespace PierrotBallNode

#endif
