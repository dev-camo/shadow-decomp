#ifndef GAME_UNKENEMYKIND_H
#define GAME_UNKENEMYKIND_H

/* The kind of an enemy, which each enemy class passes to Enemy's constructor and which indexes the
 * enemy tables (type and enumerator names inferred). The enumerators follow the classes and the
 * file names in lbl_804CBF2C ("GunSoldierData.one" to "EggShadowAndroidData.one"). The original has
 * an enum here: five of EnemyParamCommon's table lookups load the kind before the table's address,
 * as GC/2.7 does for a getter that returns an enum and not for one that returns an int. */
enum UnkEnemyKind {
    ENEMY_GUN_SOLDIER,
    ENEMY_GUN_BEETLE,
    ENEMY_GUN_BIGFOOT,
    ENEMY_GUN_ROBOT,
    ENEMY_BK_GIANT,
    ENEMY_BK_SOLDIER,
    ENEMY_BK_WING_LARGE,
    ENEMY_BK_WING_SMALL,
    ENEMY_BK_WORM,
    ENEMY_BK_LARVA,
    ENEMY_BK_CHAOS,
    ENEMY_BK_NINJA,
    ENEMY_EGG_PAWN,
    ENEMY_EGG_PIERROT,
    ENEMY_EGG_SHADOW_ANDROID
};

#endif
