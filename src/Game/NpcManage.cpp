/* Game/NpcManage.cpp (file name inferred from Player::Npc::NpcManageUnit RTTI, mirroring
 * Game/PlayerManage.cpp; USA (GUPE8P) 0x800746E0..0x80075E30). Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/NpcManage.h"
#include "Game/Npc.h"
#include "Game/PlayerCommands.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/MissionManager.h"
#include <algorithm>
#include <vector>

namespace Player {
namespace Npc {

NpcManageUnit::NpcManageUnit(const boost::shared_ptr<Npc> &npc) : m_npc(npc) {}

NpcManageUnit::~NpcManageUnit() {
    m_npc->fn_80078B54();
}

} // namespace Npc
} // namespace Player

NpcManager::NpcManager() {
    m_units.reserve(4);
    m_canAttack = true;
}

NpcManager::~NpcManager() {}

void NpcManager::Register(const boost::shared_ptr<Player::Npc::Npc> &npc) {
    m_units.push_back(
        boost::shared_ptr<Player::Npc::NpcManageUnit>(new Player::Npc::NpcManageUnit(npc)));
}

void NpcManager::Unregister(const boost::shared_ptr<Player::Npc::Npc> &npc) {
    for (NpcManager::UnitList::iterator it = m_units.begin(); it != m_units.end(); ++it) {
        boost::shared_ptr<Player::Npc::NpcManageUnit> unit(*it);
        if (unit->m_npc == npc) {
            m_units.erase(it);
            return;
        }
    }
}

void NpcManager::Clear() {
    m_units.clear();
}

/* The predicate that remove_if uses in FinishForContinue (name inferred). */
static bool IsNotSaved(boost::shared_ptr<Player::Npc::NpcManageUnit> unit) {
    return !unit->m_npc->fn_800739B8();
}

void NpcManager::FinishForContinue() {
    m_units.erase(std::remove_if(m_units.begin(), m_units.end(), IsNotSaved), m_units.end());
}

void NpcManager::Continue() {
    MissionType selected = MissionManager::Instance()->m_selected;
    for (NpcManager::UnitList::iterator it = m_units.begin(); it != m_units.end(); ++it) {
        boost::shared_ptr<Player::Npc::NpcManageUnit> unit(*it);
        if (unit->m_npc->fn_80073A08() == selected) {
            unit->m_npc->ReceiveCommand(new Player::Npc::ShowCommand(2, 0));
        }
    }
}

void NpcManager::Save() {
    for (NpcManager::UnitList::iterator it = m_units.begin(); it != m_units.end(); ++it) {
#if defined(VERSION_GUPE8P)
        boost::shared_ptr<Player::Npc::NpcManageUnit> unit(*it);
        unit->m_npc->fn_800739E0();
#else
        boost::shared_ptr<Player::Npc::Npc> npc((*it)->m_npc);
        if (npc->fn_80073708()) {
            npc->fn_800739E0();
        }
#endif
    }
}

void NpcManager::ShowNpcs(MissionType type) {
    for (NpcManager::UnitList::iterator it = m_units.begin(); it != m_units.end(); ++it) {
        boost::shared_ptr<Player::Npc::NpcManageUnit> unit(*it);
        boost::shared_ptr<Player::Npc::Npc> npc(unit->m_npc);
        if (npc->fn_80073A08() == type) {
            npc->ReceiveCommand(new Player::Npc::ShowCommand(1, 4));
        } else {
            npc->ReceiveCommand(new Player::Npc::HideCommand());
        }
    }
}

boost::weak_ptr<CharInfo> NpcManager::GetNpc(int character) {
    for (NpcManager::UnitList::iterator it = m_units.begin(); it != m_units.end(); ++it) {
        boost::shared_ptr<Player::Npc::NpcManageUnit> unit(*it);
        if (unit->m_npc->m_character == character) {
            return unit->m_npc;
        }
    }
    return boost::weak_ptr<CharInfo>();
}

int NpcManager::GetActiveCharacter() {
    MissionType selected = MissionManager::Instance()->m_selected;
    for (NpcManager::UnitList::iterator it = m_units.begin(); it != m_units.end(); ++it) {
        boost::shared_ptr<Player::Npc::Npc> npc((*it)->m_npc);
        if (npc->fn_80073708() && npc->fn_80073A08() == selected) {
            return npc->m_character;
        }
    }
    return 0;
}

int NpcManager::GetMetCharacter(MissionType type) {
    for (NpcManager::UnitList::iterator it = m_units.begin(); it != m_units.end(); ++it) {
        boost::shared_ptr<Player::Npc::Npc> npc((*it)->m_npc);
        if (npc->fn_800736E4() && npc->fn_80073A08() == type) {
            return npc->m_character;
        }
    }
    return 0;
}
