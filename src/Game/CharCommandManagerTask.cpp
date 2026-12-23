/* CharCommandManagerTask and the two sets of command queues it dispatches.
 * File name inferred from CharCommandManagerTask (class name from RTTI). */
#include "Game/CharCommandManagerTask.h"
#include "Game/CharCommand.h"
#include "Game/CharCommandUnit.h"
#include "Game/Gadget.h"
#include "Game/Singleton.h"
#include "Game/CharCommandManager.h"
#include "Game/SetAdapter.h"
#include "Game/UnkOwnerManager_800C9B84.h"
#include "boost/shared_ptr.hpp"

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

typedef Singleton<CharCommandManager, CreateStatic<CharCommandManager> > ManagerSingleton;

CharCommandManager::CharCommandManager() {
    for (int set = 0; set < 2; set++) {
        for (int priority = 0; priority < 7; priority++) {
            field_0xC[set][priority].reserve(0x40);
        }
    }
}

CharCommandManager::~CharCommandManager() {}

/* Goes through the seven queues of the current set in order, with field_0x8 set to the queue's
 * priority. A null entry is skipped. A command with bit 0 of its m_flags set is only deleted.
 * Otherwise, with bit 2 set, the command is passed to the handler of its unit when the unit still
 * exists; with bit 2 clear, the owners with the command's field_0x6 as their id are walked and
 * nothing is done with them. Each command is then deleted, and the queue is emptied. Finally
 * field_0x8 is set to 7, the other set becomes the current one and field_0x0 is cleared. */
void CharCommandManager::fn_801DA204(float) {
    field_0x0 = 1;
    for (int priority = 0; priority < 7; priority++) {
        field_0x8 = priority;
        for (std::vector<CharCommand *>::iterator it = field_0xC[field_0x4][priority].begin();
             it != field_0xC[field_0x4][priority].end();) {
            CharCommand *command = *it;
            ++it;
            if (command != 0) {
                if (!(command->m_flags & 1)) {
                    if (command->m_flags & 4) {
                        if (boost::shared_ptr<CharCommandUnit> unit = command->m_unit.lock()) {
                            fn_8019FEF8(unit->m_handler.field_0x0, command);
                        }
                    } else {
                        /* Original behaviour: the loop has no effect in this build. */
                        for (SetAdapter *owner = fn_800CB560(UnkOwnerManager_800C9B84::Instance(),
                                                             command->field_0x6);
                             owner != 0; owner = owner->m_next) {
                        }
                    }
                }
                delete command;
            }
        }
        /* Original behaviour: the size is read and not used. */
        field_0xC[field_0x4][priority].size();
        field_0xC[field_0x4][priority].clear();
    }
    field_0x8 = 7;
    field_0x4 = field_0x4 == 0 ? 1 : 0;
    field_0x0 = 0;
}

void CharCommandManager::fn_801DA0DC(int priority) {
    for (std::vector<CharCommand *>::iterator it = field_0xC[field_0x4][priority].begin();
         it != field_0xC[field_0x4][priority].end(); ++it) {
        delete *it;
    }
    field_0xC[field_0x4][priority].clear();
}

/* When bit 0 of field_0xB4 is clear (no CharCommandManagerTask has set it, or the task's destructor
 * or fn_801D9E4C has cleared it), deletes command and returns false; the delete expression skips a
 * null command. Otherwise command must be live and not null: the address of its weak pointer m_unit
 * is formed without a null check (USA (GUPE8P) 0x801D9FA4) and unit is assigned to it. setBits are
 * then set in its m_flags and only keepBits kept, the command is appended to the queue of its
 * priority, the manager owns it from then on, and true is returned. The priority is not checked:
 * valid values are 0 to 6. While fn_801DA204 runs (field_0x0 set) the command goes to the other
 * set. */
bool CharCommandManager::SendCommand(CharCommand *command, boost::shared_ptr<CharCommandUnit> unit,
                                     u8 setBits, u8 keepBits) {
    if (!field_0xB4.Test(0)) {
        delete command;
        return false;
    }
    CharCommand &queued = *command;
    queued.m_unit = unit;
    queued.m_flags |= setBits;
    queued.m_flags &= keepBits;
    if (field_0x0) {
        if (field_0x4 == 0) {
            field_0xC[1][command->m_priority].push_back(command);
        } else {
            field_0xC[0][command->m_priority].push_back(command);
        }
    } else {
        field_0xC[field_0x4][command->m_priority].push_back(command);
    }
    return true;
}

void CharCommandManager::Cancel(int priority) {
    if (field_0x8 == 7) {
        fn_801DA0DC(priority);
    } else if (priority > field_0x8) {
        fn_801DA0DC(priority);
    }
}

void CharCommandManager::fn_801D9E4C() {
    field_0x8 = 7;
    for (int set = 0; set < 2; set++) {
        for (int priority = 0; priority < 7; priority++) {
            field_0xC[set][priority].clear();
        }
    }
    field_0x0 = 0;
    field_0x4 = 0;
    field_0xB4.Reset(0);
}

void CharCommandManager::fn_801D9E00() {
    for (int priority = 0; priority < 7; priority++) {
        fn_801DA0DC(priority);
    }
    fn_801D9E4C();
}

const char *CharCommandManagerTask::s_name = "CharCommandManagerTask";

CharCommandManagerTask::CharCommandManagerTask(Task *parent) : Task(parent) {
    m_name = s_name;
    SetUpdateWhilePaused();
    ManagerSingleton::Instance()->field_0xB4.Set(0);
}

CharCommandManagerTask::~CharCommandManagerTask() {
    ManagerSingleton::Instance()->field_0xB4.Reset(0);
}

void CharCommandManagerTask::Update(float dt) {
    ManagerSingleton::Instance()->fn_801DA204(dt);
}
