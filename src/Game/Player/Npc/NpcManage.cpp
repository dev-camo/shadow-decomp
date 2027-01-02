/* NpcManage.cpp (file name inferred from Player::Npc::NpcManageUnit RTTI, mirroring
 * PlayerManage.cpp; USA (GUPE8P) 0x800746E0..0x80075E30). Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Player/Npc/NpcManage.h"
#include "Game/Player/Npc/Npc.h"
#include "Game/Player/Npc/NpcCommand.h"
#include "Game/Mission/MissionManager.h"
#include <algorithm>
#include <vector>

namespace Player {
namespace Npc {

NpcManageUnit::NpcManageUnit(const boost::shared_ptr<Npc> &npc) : m_npc(npc) {}

NpcManageUnit::~NpcManageUnit() {
    m_npc->Finalize();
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
    for (NpcManager::UnitList::iterator it = m_units.begin(); it != m_units.end(); it++) {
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
    return !unit->m_npc->IsSaved();
}

void NpcManager::FinishForContinue() {
    m_units.erase(std::remove_if(m_units.begin(), m_units.end(), IsNotSaved), m_units.end());
}

void NpcManager::Continue() {
    Mission::Type::Id selected = MissionManager::Instance()->m_selected;
    for (NpcManager::UnitList::iterator it = m_units.begin(); it != m_units.end(); it++) {
        boost::shared_ptr<Player::Npc::NpcManageUnit> unit(*it);
        if (unit->m_npc->GetMissionType() == selected) {
            unit->m_npc->ReceiveCommand(
                new Player::Npc::ShowCommand(Player::Npc::ShowCommand::REASON_CONTINUED, 0));
        }
    }
}

void NpcManager::Save() {
    for (NpcManager::UnitList::iterator it = m_units.begin(); it != m_units.end(); it++) {
#if defined(VERSION_GUPE8P) || defined(VERSION_SLUS_212_61)
        boost::shared_ptr<Player::Npc::NpcManageUnit> unit(*it);
        unit->m_npc->Save();
#else
        boost::shared_ptr<Player::Npc::Npc> npc((*it)->m_npc);
        if (npc->IsActive()) {
            npc->Save();
        }
#endif
    }
}

void NpcManager::ShowNpcs(Mission::Type::Id type) {
    for (NpcManager::UnitList::iterator it = m_units.begin(); it != m_units.end(); it++) {
        boost::shared_ptr<Player::Npc::NpcManageUnit> unit(*it);
        boost::shared_ptr<Player::Npc::Npc> npc(unit->m_npc);
        if (npc->GetMissionType() == type) {
            npc->ReceiveCommand(
                new Player::Npc::ShowCommand(Player::Npc::ShowCommand::REASON_MISSION_SELECTED, 4));
        } else {
            npc->ReceiveCommand(new Player::Npc::HideCommand());
        }
    }
}

boost::weak_ptr<CharInfo> NpcManager::GetNpc(int character) {
    for (NpcManager::UnitList::iterator it = m_units.begin(); it != m_units.end(); it++) {
        boost::shared_ptr<Player::Npc::NpcManageUnit> unit(*it);
        if (unit->m_npc->m_character == character) {
            return unit->m_npc;
        }
    }
    return boost::weak_ptr<CharInfo>();
}

int NpcManager::GetActiveCharacter() {
    Mission::Type::Id selected = MissionManager::Instance()->m_selected;
    for (NpcManager::UnitList::iterator it = m_units.begin(); it != m_units.end(); it++) {
        boost::shared_ptr<Player::Npc::Npc> npc((*it)->m_npc);
        if (npc->IsActive() && npc->GetMissionType() == selected) {
            return npc->m_character;
        }
    }
    return 0;
}

int NpcManager::GetMetCharacter(Mission::Type::Id type) {
    for (NpcManager::UnitList::iterator it = m_units.begin(); it != m_units.end(); it++) {
        boost::shared_ptr<Player::Npc::Npc> npc((*it)->m_npc);
        if (npc->HasMetPlayer() && npc->GetMissionType() == type) {
            return npc->m_character;
        }
    }
    return 0;
}
