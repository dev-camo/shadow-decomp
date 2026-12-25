#ifndef GAME_NPCBEHAVIORTABLE_H
#define GAME_NPCBEHAVIORTABLE_H

#include "Game/PlayerBehavior.h"
#include "layout_check.h"

/* The behaviour tables of the NPC behaviour factories (Game/SonicTypeBehaviorFactory.cpp and
 * Game/FlyTypeBehaviorFactory.cpp). Unlike Player::Shadow::ShadowBehavior's table, which is
 * indexed by behaviour id, these list (id, record) pairs in no particular order and end with an
 * entry whose id is kNpcBehaviorIdEnd. Each factory's Create searches its table up to that entry.
 * Struct and constant names are inferred. */

/* One entry of a behaviour table: the record of behaviour id. */
struct NpcBehaviorEntry {
    /* 0x0 */ int id;
    /* 0x4 */ const Player::Behavior::UnkBehaviorRecord_80521CC8 *record;
};
CHECK_SIZEOF(NpcBehaviorEntry, 0x8);

/* The id of the entry that ends a table (inferred name): the number of behaviour ids, the size of
 * Player::Shadow::ShadowBehavior's table. */
const int kNpcBehaviorIdEnd = 0x25;

#endif
