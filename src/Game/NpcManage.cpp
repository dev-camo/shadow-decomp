/* Game/NpcManage.cpp (file name inferred from Player::Npc::NpcManageUnit RTTI, mirroring
 * Game/PlayerManage.cpp; USA (GUPE8P) 0x800746E0..0x80075E30). Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/NpcManage.h"
#include "Game/Npc.h"
#include "Game/PlayerCommands.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/UnkManager_8006D6A8.h"
#include <algorithm>
#include <vector>

namespace Player {
namespace Npc {

NpcManageUnit::NpcManageUnit(const boost::shared_ptr<Npc> &npc) : field_0x0(npc) {}

/* Matching workaround: auto_inline around this destructor keeps boost::checked_delete<NpcManageUnit>
 * out of line (USA (GUPE8P) 0x80074F7C, 0x24 bytes); without it checked_delete is expanded into
 * boost::checked_deleter<NpcManageUnit>::operator() (USA 0x80074F58). Same pattern as
 * Game/PlayerManage.cpp; revisit if a destructor called from checked_delete turns out to be
 * inlined in the original. */
#pragma auto_inline on
NpcManageUnit::~NpcManageUnit() {
    fn_80078B54(field_0x0.get());
}
#pragma auto_inline reset

} // namespace Npc
} // namespace Player

UnkManager_8006F754::UnkManager_8006F754() {
    field_0x0.reserve(4);
    field_0xC = 1;
}

UnkManager_8006F754::~UnkManager_8006F754() {}

void fn_80074D94(UnkManager_8006F754 *manager, const boost::shared_ptr<Player::Npc::Npc> &npc) {
    manager->field_0x0.push_back(
        boost::shared_ptr<Player::Npc::NpcManageUnit>(new Player::Npc::NpcManageUnit(npc)));
}

void fn_80074CE8(UnkManager_8006F754 *manager, const boost::shared_ptr<Player::Npc::Npc> &npc) {
    for (UnkManager_8006F754::UnitList::iterator it = manager->field_0x0.begin();
         it != manager->field_0x0.end(); ++it) {
        boost::shared_ptr<Player::Npc::NpcManageUnit> unit(*it);
        if (unit->field_0x0 == npc) {
            manager->field_0x0.erase(it);
            return;
        }
    }
}

void fn_80074CA8(UnkManager_8006F754 *manager) {
    manager->field_0x0.clear();
}

static bool fn_80074C74(boost::shared_ptr<Player::Npc::NpcManageUnit> unit) {
    return !unit->field_0x0->fn_800739B8();
}

void fn_80074C10(UnkManager_8006F754 *manager) {
    manager->field_0x0.erase(
        std::remove_if(manager->field_0x0.begin(), manager->field_0x0.end(), fn_80074C74),
        manager->field_0x0.end());
}

void fn_80074B58(UnkManager_8006F754 *manager) {
    UnkMissionType selected = UnkManager_8006D6A8::Instance()->m_selected;
    for (UnkManager_8006F754::UnitList::iterator it = manager->field_0x0.begin();
         it != manager->field_0x0.end(); ++it) {
        boost::shared_ptr<Player::Npc::NpcManageUnit> unit(*it);
        if (unit->field_0x0->fn_80073A08() == selected) {
            unit->field_0x0->fn_801DC980(new Player::Npc::ShowCommand(2, 0));
        }
    }
}

void fn_80074AEC(UnkManager_8006F754 *manager) {
    for (UnkManager_8006F754::UnitList::iterator it = manager->field_0x0.begin();
         it != manager->field_0x0.end(); ++it) {
#if defined(VERSION_GUPE8P)
        boost::shared_ptr<Player::Npc::NpcManageUnit> unit(*it);
        unit->field_0x0->fn_800739E0();
#else
        boost::shared_ptr<Player::Npc::Npc> npc((*it)->field_0x0);
        if (npc->fn_80073708()) {
            npc->fn_800739E0();
        }
#endif
    }
}

void fn_800749FC(UnkManager_8006F754 *manager, UnkMissionType type) {
    for (UnkManager_8006F754::UnitList::iterator it = manager->field_0x0.begin();
         it != manager->field_0x0.end(); ++it) {
        boost::shared_ptr<Player::Npc::NpcManageUnit> unit(*it);
        boost::shared_ptr<Player::Npc::Npc> npc(unit->field_0x0);
        if (npc->fn_80073A08() == type) {
            npc->fn_801DC980(new Player::Npc::ShowCommand(1, 4));
        } else {
            npc->fn_801DC980(new Player::Npc::HideCommand());
        }
    }
}

boost::weak_ptr<CharInfo> fn_8007488C(UnkManager_8006F754 *manager, int id) {
    for (UnkManager_8006F754::UnitList::iterator it = manager->field_0x0.begin();
         it != manager->field_0x0.end(); ++it) {
        boost::shared_ptr<Player::Npc::NpcManageUnit> unit(*it);
        if (unit->field_0x0->m_character == id) {
            return unit->field_0x0;
        }
    }
    return boost::weak_ptr<CharInfo>();
}

int fn_800747E0(UnkManager_8006F754 *manager) {
    UnkMissionType selected = UnkManager_8006D6A8::Instance()->m_selected;
    for (UnkManager_8006F754::UnitList::iterator it = manager->field_0x0.begin();
         it != manager->field_0x0.end(); ++it) {
        boost::shared_ptr<Player::Npc::Npc> npc((*it)->field_0x0);
        if (npc->fn_80073708() && npc->fn_80073A08() == selected) {
            return npc->m_character;
        }
    }
    return 0;
}

int fn_800746E0(UnkManager_8006F754 *manager, UnkMissionType type) {
    for (UnkManager_8006F754::UnitList::iterator it = manager->field_0x0.begin();
         it != manager->field_0x0.end(); ++it) {
        boost::shared_ptr<Player::Npc::Npc> npc((*it)->field_0x0);
        if (npc->fn_800736E4() && npc->fn_80073A08() == type) {
            return npc->m_character;
        }
    }
    return 0;
}
