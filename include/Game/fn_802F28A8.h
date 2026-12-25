#ifndef GAME_FN_802F28A8_H
#define GAME_FN_802F28A8_H

#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

namespace Player {
class PlayerBase;
namespace Npc {
class Npc;
}
} // namespace Player

/* Hint requests made by player code (names unknown but for the last one; signatures, parameter
 * names and the reference spellings inferred). Each one makes at most one request: it passes a
 * message id and a branch to a file-local function that calls UnkManager_80109D64::EntryMessage
 * with them and 1 only when the id is not negative. Most ids come from a table with one row for
 * each value of g_gameState.currentStage.stageIndex. The npc is what boost::dynamic_pointer_cast to
 * Player::Npc::Npc gives for the locked player, and the branch is fn_801FAAC4 of its fn_80073A08
 * unless stated otherwise. None of them checks the result of the cast. */
extern "C" {
/* Only when (count - 1) % 3 is 0: requests the first id of the npc's character plus
 * ((count - 1) / 3) % 3, or nothing when that character has none (a negative id). For Maria the
 * offset grows by 3 for group 0 when the stage (g_gameState.currentStage.stageId) is 504 and by 6
 * for group 2; for the other characters by 6 for group 1 and by 3 for group 2.
 * EnemyDeadByPlayerCommand passes its two numbers, which its description prints as "Group" and
 * "Count". */
void fn_802F28A8(const boost::shared_ptr<Player::Npc::Npc> &npc, int group, int count);
/* Unless the weak pointer has expired: requests message 441 when fn_8040EE90's random value is at
 * most chance, otherwise the id at 0xC of the row with the index that fn_8040EA90(4) returns. */
void fn_802F299C(const boost::weak_ptr<Player::PlayerBase> &player, float chance);
/* As fn_802F299C without a player: the branch is fn_801FAAC4(MISSION_NORMAL), and the random index
 * comes from fn_8040EA90(2) instead of fn_8040EA90(4) when g_gameState.currentStage.isBoss is
 * set. */
void fn_802F2A9C(float chance);
/* Unless the weak pointer has expired: requests the row's id at 0x1C. */
void fn_802F2B40(const boost::weak_ptr<Player::PlayerBase> &player);
}
/* Unless the weak pointer has expired: requests the row's id at index n of the first three, where
 * n is the npc's fn_800736FC result, replaced by 2 unless it is less than 2 (no lower limit). An
 * npc calls it when it becomes the player's partner (Npc::fn_80073AD0). The North American Xbox
 * release prints "CallMessageChangeNpc() was called for something that is not an NPC", in Japanese,
 * in this function (0xAEBE0) and in the two that also look for the npc, fn_802F2B40 and fn_802F299C
 * (0xAED10 and 0xAEEC0); the name fits only this one (inferred). */
void CallMessageChangeNpc(const boost::weak_ptr<Player::PlayerBase> &player);

#endif
