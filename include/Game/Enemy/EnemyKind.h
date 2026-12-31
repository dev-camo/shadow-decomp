#ifndef GAME_ENEMY_ENEMYKIND_H
#define GAME_ENEMY_ENEMYKIND_H

/* Enemy uses the kind to select its name, character id and resource key. The enumerators
 * follow the classes and the filenames from GunSoldierData.one to EggShadowAndroidData.one.
 * The type and enumerator names are inferred.
 *
 * The PS2 release (SLUS-21261, 0x3C2A84) reads the kind as a signed byte. Changing the return
 * type of Enemy::GetKind to int swaps the registers for the enemy and the movement table in
 * five EnemyParamCommon queries on GameCube. */
enum EnemyKind {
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
