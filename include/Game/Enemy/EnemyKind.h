#ifndef GAME_ENEMY_ENEMYKIND_H
#define GAME_ENEMY_ENEMYKIND_H

/* Enemy uses the kind to select its name, character id and resource key. The enumerators
 * follow the classes and the filenames from GunSoldierData.one to EggShadowAndroidData.one.
 * The type and enumerator names are inferred.
 *
 * The PS2 release (SLUS-21261) loads a signed byte in Enemy::GetKind (0x3C2A84) and
 * sign-extends the argument of GetEnemyKindName (0x48CBB0). CodeWarrior gives this enum a
 * signed byte only with a negative enumerator. The value -1 is inferred from ENEMY_GROUP_NONE.
 * Only kinds 0 to 14 index the tables.
 *
 * Changing the return type of Enemy::GetKind to int swaps the registers for the enemy and the
 * movement table in five EnemyParamCommon queries on GameCube. */
enum EnemyKind {
    ENEMY_KIND_NONE = -1,
    ENEMY_GUN_SOLDIER = 0,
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
