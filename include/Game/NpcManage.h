#ifndef GAME_NPCMANAGE_H
#define GAME_NPCMANAGE_H

#include "Game/Singleton.h"
#include "Game/UnkManager_8006F754.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include <vector>
#include "layout_check.h"

namespace Player {
namespace Npc {
class Npc;

/* Player::Npc::NpcManageUnit (class name from RTTI). Holds one registered Npc; its destructor
 * calls fn_80078B54 on that Npc. */
class NpcManageUnit {
  public:
    explicit NpcManageUnit(const boost::shared_ptr<Npc> &npc);
    ~NpcManageUnit();

    /* 0x0 */ boost::shared_ptr<Npc> field_0x0;
};
CHECK_SIZEOF(NpcManageUnit, 0x8);
} // namespace Npc
} // namespace Player

/* The NPC manager (placeholder name after its accessor, USA (GUPE8P) 0x8006F754; the class has no
 * RTTI). Owns a list of NpcManageUnit objects (reserving 4 in its constructor) and a flag byte at
 * 0xC (initialised to 1; cleared by BlackBull0210CtrlUnit_MoveMotion::Update). */
class UnkManager_8006F754 : public Sonicteam::System::Singleton<UnkManager_8006F754> {
  public:
    typedef std::vector<boost::shared_ptr<Player::Npc::NpcManageUnit> > UnitList;

    UnkManager_8006F754();
    ~UnkManager_8006F754();

    /* 0x00 */ UnitList field_0x0;
    /* 0x0C */ u8 field_0xC;
};
CHECK_OFFSETOF(UnkManager_8006F754, field_0xC, 0xC);
CHECK_SIZEOF(UnkManager_8006F754, 0x10);

#endif
