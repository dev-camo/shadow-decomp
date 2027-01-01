/* The panel groups of the ELEC_PANEL gadget: the data that all panels share and the task that
 * checks the groups (classes described in ElecPanelManagerTask.h). File name inferred from the
 * task's class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first).
 *
 * This is a file of its own behind ElecPanel.cpp: the type record of Task (USA (GUPE8P)
 * 0x805EA55C and 0x805EA590) and the allocator's message (0x804F50BC and 0x804F5144) exist once in
 * the data of each part, and the gadget's load callback calls the task's constructor (0x8025B4A0),
 * which the compiler expands when both are in one file. In the North American Xbox release the data
 * of each gadget file has its own copy of a constant, 0.0001f, in front of the vtables: ElecPanel's
 * is at 0x46BE54, the task's at 0x46BF1C and that of the next file, ElecPillar's, at 0x46BF54. */
#include "Game/Gadget/Cyber/ElecPanelManagerTask.h"
#include "Game/Gadget/Cyber/ElecPanel.h"
#include "Game/Set/SetAdapter.h"
#include "Game/Gadget/GadgetSwitchManager.h"
#include "Game/Set/SetManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"

ElecPanelManager::ElecPanelManager() : m_task(0) {}

void ElecPanelManager::CollectOwners() {
    for (int id = 1; id < 256; id++) {
        for (SetAdapter *owner = SetManager::Instance()->GetAdapters(id); owner;
             owner = owner->m_next) {
            if (owner->GetKind() == 0x7D2) {
                m_ownersByGroup.insert(std::make_pair(static_cast<u8>(id), owner));
            }
        }
    }
}

void ElecPanelManager::RegisterPanel(ElecPanel *panel) {
    m_panelsByOwner.insert(std::make_pair(panel->m_owner, panel));
}

void ElecPanelManager::UnregisterPanel(ElecPanel *panel) {
    std::map<SetAdapter *, ElecPanel *>::iterator entry;
    if ((entry = m_panelsByOwner.find(panel->m_owner)) != m_panelsByOwner.end()) {
        m_panelsByOwner.erase(entry);
    }
}

/* Matching workaround: stand-in for a function that the linker removed from the shipped binary,
 * because nothing calls it (name unknown). The compiler writes its copy of a template function
 * behind the first function that uses it. The copies of make_pair and of the pair's conversion
 * (USA (GUPE8P) 0x8025BD50 and 0x8025BD3C) stand in front of UnregisterPanel, behind
 * RemoveOwner and its own copies, although neither uses them, so a function that did was
 * defined here. The PS2 release (SLUS-21261) has them at the same place (0x52FCB0 and 0x52FC90).
 * The body is that of OwnerSet::AddOwner (0x80260CE8): that class collects and removes the
 * owners of the ELEC_SECURITY gadgets as CollectOwners and RemoveOwner do here. Revisit if the
 * original function is found. */
void ElecPanelManager::UnkDeadStripped_8025BD3C(SetAdapter *owner) {
    u8 group;
    owner->GetComId(&group);
    m_ownersByGroup.insert(std::make_pair(group, owner));
}

void ElecPanelManager::RemoveOwner(SetAdapter *owner) {
    std::multimap<u8, SetAdapter *>::iterator entry;
    for (entry = m_ownersByGroup.begin(); entry != m_ownersByGroup.end(); entry++) {
        if (entry->second == owner) {
            m_ownersByGroup.erase(entry);
            return;
        }
    }
}

void ElecPanelManager::QueueGroupCheck(u8 group) {
    m_pendingGroups.insert(group);
}

void ElecPanelManager::Clear() {
    m_ownersByGroup.clear();
    m_panelsByOwner.clear();
    m_pendingGroups.clear();
}

void ElecPanelManager::CheckGroups() {
    std::set<int>::const_iterator group;
    for (group = m_pendingGroups.begin(); group != m_pendingGroups.end(); group++) {
        s32 colour = -1;
        u8 id = *group;
        std::pair<std::multimap<u8, SetAdapter *>::const_iterator,
                  std::multimap<u8, SetAdapter *>::const_iterator>
            range = m_ownersByGroup.equal_range(id);
        std::multimap<u8, SetAdapter *>::const_iterator owner;
        for (owner = range.first; owner != range.second; owner++) {
            std::map<SetAdapter *, ElecPanel *>::const_iterator panel =
                m_panelsByOwner.find(owner->second);
            if (panel != m_panelsByOwner.end()) {
                if (colour == -1) {
                    colour = panel->second->m_colour;
                } else if (colour != panel->second->m_colour) {
                    break;
                }
            }
        }
        if (owner == range.second) {
            SwitchManager::Instance()->SetState(*group, 1);
            AudioManager::Instance()->Play(SE_Z2054_COLORPANEL_ON, 0, 0);
        }
    }
    m_pendingGroups.clear();
}

ElecPanelManagerTask::ElecPanelManagerTask(Task *parent) : Task(parent) {}

ElecPanelManagerTask::~ElecPanelManagerTask() {
    ElecPanelManagerSingleton::Instance()->m_task = 0;
}

void ElecPanelManagerTask::Update(float dt) {
    ElecPanelManagerSingleton::Instance()->CheckGroups();
}
