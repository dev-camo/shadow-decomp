#ifndef GAME_NPCBEHAVIORTABLE_H
#define GAME_NPCBEHAVIORTABLE_H

#include "Game/PlayerBehavior.h"
#include "layout_check.h"

/* The behaviour tables of the NPC behaviour factories (Game/SonicTypeBehaviorFactory.cpp and
 * Game/FlyTypeBehaviorFactory.cpp). The table of Player::Shadow::ShadowBehavior is indexed by the
 * id; these list each id with its descriptor, in no particular order, and end with an entry for
 * Type::Max. Each factory's Create searches its table up to that entry. */

/* One entry of a behaviour table (name inferred). */
struct NpcBehaviorEntry {
    /* 0x0 */ Player::Behavior::Type::Id id;
    /* 0x4 */ const Player::Behavior::BehaviorDesc *desc;
};
CHECK_SIZEOF(NpcBehaviorEntry, 0x8);

#endif
