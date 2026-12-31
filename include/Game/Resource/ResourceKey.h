#ifndef GAME_RESOURCE_RESOURCEKEY_H
#define GAME_RESOURCE_RESOURCEKEY_H

/* The fixed keys of ResourceManager, named after the file that the game registers under each (type
 * and enumerator names inferred; no use of 4 or 5 is known). The manager also gives out keys of its
 * own, so its functions take an int. The original has an enum here: the PS2 release (SLUS-21261),
 * whose enums take one byte, stores the key of an enemy and of a gadget model in a byte, and
 * EnemyShield::Impl::CreateModel (USA 0x801A7D90) gets the original register for the key
 * with an enum return from Enemy::GetResourceKey. */
enum ResourceKey {
    RESOURCE_COMMON_GADGET = 0, /* stg_cmn_gdt.one */
    RESOURCE_STAGE_GADGET,      /* the stage's own gadget file */
    RESOURCE_WEAPON,            /* common/WeaponResource.one */
    RESOURCE_VEHICLE,           /* common/vehicleResource.one */
    RESOURCE_ENEMY_PATH = 6,    /* enemy/EnemyPath.one */
    RESOURCE_GUN_SOLDIER,       /* the enemies in the order of EnemyKind */
    RESOURCE_GUN_BEETLE,
    RESOURCE_GUN_BIGFOOT,
    RESOURCE_GUN_ROBOT,
    RESOURCE_BK_GIANT,
    RESOURCE_BK_SOLDIER,
    RESOURCE_BK_WING_LARGE,
    RESOURCE_BK_WING_SMALL,
    RESOURCE_BK_WORM,
    RESOURCE_BK_LARVA,
    RESOURCE_BK_CHAOS,
    RESOURCE_BK_NINJA,
    RESOURCE_EGG_PAWN,
    RESOURCE_EGG_PIERROT,
    RESOURCE_EGG_SHADOW_ANDROID,
    RESOURCE_BOSS,     /* the stage's boss */
    RESOURCE_KEY_COUNT /* the first key that the manager gives out itself */
};

#endif
