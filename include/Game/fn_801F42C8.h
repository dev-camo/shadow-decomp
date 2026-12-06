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
 * that of pointer parameters.
 *
 * The function tests none of these conditions (addresses are USA (GUPE8P) ones). Once player locks
 * and the cast to Player::Npc::Npc succeeds, the NPC's state at 0x290 must be live: fn_80073914
 * (called at 0x801F432C), fn_8007382C (0x801F4350), fn_80073708 (0x801F435C) and, on the path
 * without the follow, fn_80073964 (0x801F4454) read it, and on the follow path fn_8007363C
 * (0x801F4370) copies the weak pointer at 0x1C of it. When the followed player is out of range, the
 * NPC's controller at 0x224 must be live (loaded at 0x801F43E0 and passed to fn_8009EBA4 at
 * 0x801F43E4, which also uses the controller's implementation pointer untested). When fn_80073708
 * returns false, slot 0 of fn_80009548's manager must hold an entry: fn_8000D0F0's lookup
 * (fn_8000DFD0) checks the index against the manager's count and aborts when it is out of range,
 * but nothing tests the shared pointer stored in the slot, and fn_80010244 (called at 0x801F4434)
 * returns the address 8 bytes into that entry (0x80010270) without a null test, where fn_8040D180
 * (0x801F4440) reads the vector. */
extern "C" bool fn_801F42C8(const boost::weak_ptr<Player::PlayerBase> &player,
                            const Fn8040Vector3 &position);

#endif
