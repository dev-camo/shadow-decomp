#ifndef GAME_FN_801F42C8_H
#define GAME_FN_801F42C8_H

#include "Game/PlayerBase.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"

/* Returns true when the caller should skip the rest of its update (purpose inferred; the original
 * name is unknown; behaviour from its body). When player locks to a Player::Npc::Npc, it returns
 * true if that NPC's fn_80073914 does. Otherwise it compares squared distances with the square of
 * the NPC's fn_8007382C: while the NPC's fn_80073708 holds, when the player that the NPC's
 * fn_8007363C refers to is farther from the NPC, it asks the NPC's controller (at 0x224) for the
 * control with id 4 and returns true; without it, when position is farther from the vector that
 * fn_80010244 returns for index 0, it calls the NPC's fn_80073964 and returns true. It returns
 * false in every other case. The three callers pass the weak pointer at 0x260 of a player and a
 * position, and return at once when it returns true: NpcControlFlyType's update and the functions
 * that call it at USA (GUPE8P) 0x800A19CC and 0x8006F7EC. The references are inferred; the code is
 * that of pointer parameters. */
extern "C" bool fn_801F42C8(const boost::weak_ptr<Player::PlayerBase> &player,
                            const Fn8040Vector3 &position);

#endif
