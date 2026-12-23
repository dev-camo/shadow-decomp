/* The panel groups of the ELEC_PANEL gadget: the data that all panels share and the task that
 * checks the groups (classes described in Game/ElecPanelManagerTask.h). File name inferred from the
 * task's class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first).
 *
 * This is a file of its own behind Game/ElecPanel.cpp: the type record of Task (USA (GUPE8P)
 * 0x805EA55C and 0x805EA590) and the allocator's message (0x804F50BC and 0x804F5144) exist once in
 * the data of each part, and the gadget's load callback calls the task's constructor (0x8025B4A0),
 * which the compiler expands when both are in one file. In the North American Xbox release the data
 * of each gadget file has its own copy of a constant, 0.0001f, in front of the vtables: ElecPanel's
 * is at 0x46BE54, the task's at 0x46BF1C and that of the next file, ElecPillar's, at 0x46BF54. */
#include "Game/ElecPanelManagerTask.h"
#include "Game/ElecPanel.h"
#include "Game/UnkGadgetOwner_800C9CD0.h"
#include "Game/UnkManager_800CB69C.h"
#include "Game/UnkOwnerManager_800C9B84.h"
#include "Game/UnkSoundManager_80053164.h"

UnkObject_8025BEEC::UnkObject_8025BEEC() : field_0x2C(0) {}

void UnkObject_8025BEEC::fn_8025BE54() {
    for (int id = 1; id < 256; id++) {
        for (UnkGadgetOwner_800C9CD0 *owner = fn_800CB560(UnkOwnerManager_800C9B84::Instance(), id);
             owner != 0; owner = owner->m_next) {
            if (fn_800C9D24(owner) == 0x7D2) {
                field_0x0.insert(std::make_pair(static_cast<u8>(id), owner));
            }
        }
    }
}

void UnkObject_8025BEEC::fn_8025BDE0(ElecPanel *panel) {
    field_0x10.insert(std::make_pair(panel->m_owner, panel));
}

void UnkObject_8025BEEC::fn_8025BD5C(ElecPanel *panel) {
    std::map<UnkGadgetOwner_800C9CD0 *, ElecPanel *>::iterator entry;
    if ((entry = field_0x10.find(panel->m_owner)) != field_0x10.end()) {
        field_0x10.erase(entry);
    }
}

/* Matching workaround: stand-in for a function that the linker removed from the shipped binary,
 * because nothing calls it (name unknown). The compiler writes its copy of a template function
 * behind the first function that uses it. The copies of make_pair and of the pair's conversion
 * (USA (GUPE8P) 0x8025BD50 and 0x8025BD3C) stand in front of fn_8025BD5C, behind fn_8025BB94 and
 * its own copies, although neither uses them, so a function that did was defined here. The PS2
 * release (SLUS-21261) has them at the same place (0x52FCB0 and 0x52FC90). The body is that of
 * UnkOwnerSet_80260E48::AddOwner (0x80260CE8): that class collects and removes the owners of the
 * ELEC_SECURITY gadgets as fn_8025BE54 and fn_8025BB94 do here. Revisit if the original function
 * is found. */
void UnkObject_8025BEEC::UnkDeadStripped_8025BD3C(UnkGadgetOwner_800C9CD0 *owner) {
    u8 group;
    fn_800C9E60(owner, &group);
    field_0x0.insert(std::make_pair(group, owner));
}

void UnkObject_8025BEEC::fn_8025BB94(UnkGadgetOwner_800C9CD0 *owner) {
    std::multimap<u8, UnkGadgetOwner_800C9CD0 *>::iterator entry;
    for (entry = field_0x0.begin(); entry != field_0x0.end(); entry++) {
        if (entry->second == owner) {
            field_0x0.erase(entry);
            return;
        }
    }
}

void UnkObject_8025BEEC::fn_8025BAA8(u8 group) {
    field_0x20.insert(group);
}

void UnkObject_8025BEEC::Clear() {
    field_0x0.clear();
    field_0x10.clear();
    field_0x20.clear();
}

void UnkObject_8025BEEC::fn_8025B4DC() {
    std::set<int>::const_iterator group;
    for (group = field_0x20.begin(); group != field_0x20.end(); group++) {
        s32 colour = -1;
        u8 id = *group;
        std::pair<std::multimap<u8, UnkGadgetOwner_800C9CD0 *>::const_iterator,
                  std::multimap<u8, UnkGadgetOwner_800C9CD0 *>::const_iterator>
            range = field_0x0.equal_range(id);
        std::multimap<u8, UnkGadgetOwner_800C9CD0 *>::const_iterator owner;
        for (owner = range.first; owner != range.second; owner++) {
            std::map<UnkGadgetOwner_800C9CD0 *, ElecPanel *>::const_iterator panel =
                field_0x10.find(owner->second);
            if (panel != field_0x10.end()) {
                if (colour == -1) {
                    colour = panel->second->m_colour;
                } else if (colour != panel->second->m_colour) {
                    break;
                }
            }
        }
        if (owner == range.second) {
            fn_801690D0(UnkManager_800CB69C::Instance(), *group, 1);
            fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0x7236, 0, 0);
        }
    }
    field_0x20.clear();
}

ElecPanelManagerTask::ElecPanelManagerTask(Task *parent) : Task(parent) {}

ElecPanelManagerTask::~ElecPanelManagerTask() {
    UnkObjectSingleton_8025BEEC::Instance()->field_0x2C = 0;
}

void ElecPanelManagerTask::Update(float dt) {
    UnkObjectSingleton_8025BEEC::Instance()->fn_8025B4DC();
}
