#ifndef GAME_GADGET_COMMON_NPCMESSAGE_H
#define GAME_GADGET_COMMON_NPCMESSAGE_H

#include "Game/Enemy/EnemyGroup.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

namespace Player {
class PlayerBase;
namespace Npc {
class Npc;
}
} // namespace Player

/* Hint requests made by player code (CallMessageChangeNpc comes from a North American Xbox release
 * string; the other function names, file name, signatures, parameter names and reference spellings
 * are inferred). Each one makes at most one request: it passes a message id and a branch to a
 * file-local function that calls MessageManager::EntryMessage with them and 1 only when the id is
 * not negative. Most ids come from a table with one row for each stage. The npc is what
 * boost::dynamic_pointer_cast to Player::Npc::Npc gives for the locked player, and the branch is
 * the one of the npc's mission (GetMessageBranch) unless stated otherwise. None of them checks the
 * result of the cast. */

/* Requests a message for every third enemy, the first one included (count 1, 4, 7 and so on). The
 * messages of a character stand in sets of three, which are used in turn. For Maria, the second set
 * belongs to GUN in stage 504 and the third to the Black Arms. For the other characters, the second
 * set belongs to the Black Arms and the third to Eggman. The remaining groups use the first set. A
 * character without messages (a negative id) requests nothing. EnemyDeadByPlayerCommand passes its
 * m_group and m_count. */
void CallMessageEnemyDeadByPlayer(const boost::shared_ptr<Player::Npc::Npc> &npc, EnemyGroup group,
                                  int count);
/* Unless the weak pointer has expired: requests message 441 when RandomFloat's random value is at
 * most chance, otherwise one of the row's four wait-talking ids chosen by RandomInt(4). */
void CallMessageWaitTalkingNpc(const boost::weak_ptr<Player::PlayerBase> &player, float chance);
/* As CallMessageWaitTalkingNpc without a player: the branch is the one of Mission::Type::Normal,
 * and the random index comes from RandomInt(2) instead of RandomInt(4) when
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
