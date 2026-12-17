#ifndef GAME_NPCBEHAVIORTABLE_H
#define GAME_NPCBEHAVIORTABLE_H

#include "Game/PlayerBehavior.h"
#include "layout_check.h"

/* The behaviour tables of the NPC behaviour factories (Game/fn_80295DE4.cpp and
 * Game/fn_80296A90.cpp). Unlike Player::Shadow::ShadowBehavior's table, which is indexed by
 * behaviour id, these list (id, record) pairs in no particular order and end with an entry whose
 * id is kNpcBehaviorIdEnd. Each factory's Create searches its table up to that entry. Names are
 * placeholders or inferred. */

/* One entry of a behaviour table: the record of behaviour id. */
struct UnkBehaviorEntry_804FA558 {
    /* 0x0 */ int id;
    /* 0x4 */ const Player::Behavior::UnkBehaviorRecord_80521CC8 *record;
};
CHECK_SIZEOF(UnkBehaviorEntry_804FA558, 0x8);

/* The id of the entry that ends a table (inferred name): the number of behaviour ids, the size of
 * Player::Shadow::ShadowBehavior's table. */
const int kNpcBehaviorIdEnd = 0x25;

#endif
