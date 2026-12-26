#ifndef GAME_NPCMESSAGE_H
#define GAME_NPCMESSAGE_H

#include "Game/EnemyGroup.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

namespace Player {
class PlayerBase;
namespace Npc {
class Npc;
}
} // namespace Player

/* Hint requests made by player code (CallMessageChangeNpc comes from a North American Xbox
 * release string; the other function names, file name, signatures, parameter names and reference
 * spellings are inferred). Each one makes at most one request: it passes a message id and a branch
 * to a file-local function that calls UnkManager_80109D64::EntryMessage with them and 1 only when
 * the id is not negative. Most ids come from a table with one row for each value of
 * g_gameState.currentStage.stageIndex. The npc is what boost::dynamic_pointer_cast to
 * Player::Npc::Npc gives for the locked player, and the branch is fn_801FAAC4 of its GetMissionType
 * unless stated otherwise. None of them checks the result of the cast. */

/* Requests a message for every third enemy, the first one included (count 1, 4, 7 and so on). The
 * messages of a character stand in sets of three, which are used in turn. For Maria, the second set
 * belongs to GUN in stage 504 and the third to the Black Arms. For the other characters, the second
 * set belongs to the Black Arms and the third to Eggman. The remaining groups use the first set. A
 * character without messages (a negative id) requests nothing. EnemyDeadByPlayerCommand passes its
 * m_group and m_count. */
void CallMessageEnemyDeadByPlayer(const boost::shared_ptr<Player::Npc::Npc> &npc, EnemyGroup group,
                                  int count);
/* Unless the weak pointer has expired: requests message 441 when fn_8040EE90's random value is at
 * most chance, otherwise one of the row's four wait-talking ids chosen by fn_8040EA90(4). */
void CallMessageWaitTalkingNpc(const boost::weak_ptr<Player::PlayerBase> &player, float chance);
/* As CallMessageWaitTalkingNpc without a player: the branch is fn_801FAAC4(MISSION_NORMAL), and
 * the random index comes from fn_8040EA90(2) instead of fn_8040EA90(4) when
 * g_gameState.currentStage.isBoss is set. */
void CallMessageWaitTalking(float chance);
/* Unless the weak pointer has expired: requests the row's show-NPC id (called from ShowCommand). */
void CallMessageShowNpc(const boost::weak_ptr<Player::PlayerBase> &player);
/* Unless the weak pointer has expired: requests the row's change-NPC id at index n of the first
 * three, where n is the npc's GetMeetCount, but at most 2 (no lower limit). An npc calls it when it
 * becomes the player's partner (Npc::Update). The North American Xbox release prints
 * "CallMessageChangeNpc() was called for something that is not an NPC", in Japanese, in this
 * function (0xAEBE0) and in the two that also look for the npc, CallMessageShowNpc and
 * CallMessageWaitTalkingNpc (0xAED10 and 0xAEEC0); the name fits only this one (inferred). */
void CallMessageChangeNpc(const boost::weak_ptr<Player::PlayerBase> &player);

#endif
