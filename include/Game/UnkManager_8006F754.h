#ifndef GAME_UNKMANAGER_8006F754_H
#define GAME_UNKMANAGER_8006F754_H

#include "Game/UnkMissionType.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>

class CharInfo;
class UnkManager_8006F754;

namespace Player {
namespace Npc {
class Npc;
} // namespace Npc
} // namespace Player

/* Character lookup interface; class and method names are unknown. The full layout of
 * UnkManager_8006F754 lives in Game/NpcManage.h so callers that only pass the opaque pointer do
 * not pull in <vector>. */
extern "C" {
int fn_800746E0(UnkManager_8006F754 *manager, UnkMissionType type);
int fn_800747E0(UnkManager_8006F754 *manager);
boost::weak_ptr<CharInfo> fn_8007488C(UnkManager_8006F754 *manager, int id);
/* Sends ShowCommand(1, 4) to each listed NPC whose fn_80073A08() equals type and HideCommand()
 * to all other listed NPCs (behaviour from its body). */
void fn_800749FC(UnkManager_8006F754 *manager, UnkMissionType type);
/* Calls fn_800739E0 on each listed NPC (JP/PAL guard the call with fn_80073708(); behaviour
 * from its body). */
void fn_80074AEC(UnkManager_8006F754 *manager);
/* Sends ShowCommand(2, 0) to each listed NPC whose fn_80073A08() equals
 * UnkManager_8006D6A8::Instance()->m_selected (behaviour from its body). */
void fn_80074B58(UnkManager_8006F754 *manager);
/* Erases every listed NPC whose fn_800739B8() is false (behaviour from its body). */
void fn_80074C10(UnkManager_8006F754 *manager);
/* Clears the manager's unit list (behaviour from its body). */
void fn_80074CA8(UnkManager_8006F754 *manager);
/* Removes the first entry matching npc from the manager's list (behaviour from its body). */
void fn_80074CE8(UnkManager_8006F754 *manager, const boost::shared_ptr<Player::Npc::Npc> &npc);
/* Appends a new NpcManageUnit for npc to the manager's list (behaviour from its body). */
void fn_80074D94(UnkManager_8006F754 *manager, const boost::shared_ptr<Player::Npc::Npc> &npc);
}

#endif
