#ifndef GAME_COMMON_ITEMKIND_H
#define GAME_COMMON_ITEMKIND_H

/* The kinds of items that a player can get (Player::GetItemCommand). The enumeration is inferred:
 * the PS2 release (SLUS-21261) stores the kinds as bytes, in the item boxes' table (0x7F64D0) for
 * example. Most names follow the labels of the item boxes and balloons, such as "Unbeaten",
 * "Recover" and "1UP". */
enum ItemKind {
    ITEM_RING,
    ITEM_BARRIER,
    ITEM_HEAT_BARRIER,
    ITEM_MAGNET_BARRIER,
    ITEM_UNBEATEN, /* the player is invincible for a time */
    ITEM_RECOVER,  /* repairs the player's vehicle */
    ITEM_1UP,
    ITEM_HERO_GAUGE,
    ITEM_DARK_GAUGE,
    ITEM_BLANK /* gives nothing */
};

#endif
