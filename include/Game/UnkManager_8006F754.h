#ifndef GAME_UNKMANAGER_8006F754_H
#define GAME_UNKMANAGER_8006F754_H

#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;

namespace Player {
namespace Npc {
class Npc;
} // namespace Npc
} // namespace Player

/* Partial layout of UnkManager_8006F754 (placeholder name) covering field_0xC cleared by
 * BlackBull0210CtrlUnit_MoveMotion::Update. */
class UnkManager_8006F754 {
  public:
    /* 0x00 */ u8 field_0x0[0xC];
    /* 0x0C */ u8 field_0xC;
};
CHECK_OFFSETOF(UnkManager_8006F754, field_0xC, 0xC);

/* Character lookup interface; class and method names are unknown. */
extern "C" {
UnkManager_8006F754 *fn_8006F754();
int fn_800746E0(UnkManager_8006F754 *manager, int missionType);
int fn_800747E0(UnkManager_8006F754 *manager);
boost::weak_ptr<CharInfo> fn_8007488C(UnkManager_8006F754 *manager, int id);
/* Passes the object of each entry of the manager's list to fn_800739E0 (behaviour inferred from
 * its body). */
void fn_80074AEC(UnkManager_8006F754 *manager);
void fn_80074CA8(UnkManager_8006F754 *manager);
/* Removes the first entry matching npc from the manager's list (behaviour inferred from its body). */
void fn_80074CE8(UnkManager_8006F754 *manager, const boost::shared_ptr<Player::Npc::Npc> &npc);
/* Called by each NPC file's factory with the new NPC (behaviour not recovered; it allocates an
 * 8-byte object). */
void fn_80074D94(UnkManager_8006F754 *manager, const boost::shared_ptr<Player::Npc::Npc> &npc);
}

#endif
