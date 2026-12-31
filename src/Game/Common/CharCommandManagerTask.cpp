/* CharCommandManagerTask and the two sets of command queues that it passes on.
 * File name inferred from CharCommandManagerTask (class name from RTTI). */
#include "Game/Common/CharCommandManagerTask.h"
#include "Game/Common/CharCommand.h"
#include "Game/Common/CharCommandUnit.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Common/CharCommandManager.h"
#include "Game/Set/SetAdapter.h"
#include "Game/Set/SetManager.h"
#include "boost/shared_ptr.hpp"

CharCommandManager::CharCommandManager() {
    for (int set = 0; set < QUEUE_SET_COUNT; set++) {
        for (int priority = 0; priority < PRIORITY_COUNT; priority++) {
            m_queues[set][priority].reserve(0x40);
        }
    }
}

CharCommandManager::~CharCommandManager() {}

/* A null entry is skipped. A command that was sent through a handle is only deleted; the North
 * American Xbox release reports it (0x50107). A command that was sent to a unit goes to the unit's
 * handler when the unit still exists. For any other command the set objects with its com id are
 * walked, and nothing is done with them. */
void CharCommandManager::Update(float) {
    m_isUpdating = true;
    for (int priority = 0; priority < PRIORITY_COUNT; priority++) {
        m_currentPriority = static_cast<Priority>(priority);
        size_t deleteCount = 0;
        for (std::vector<CharCommand *>::iterator it = m_queues[m_currentSet][priority].begin();
             it != m_queues[m_currentSet][priority].end();) {
            CharCommand *command = *it;
            ++it;
            if (command) {
                if (!(command->m_flags & CharCommand::FLAG_THROUGH_HANDLE)) {
                    if (command->m_flags & CharCommand::FLAG_TO_UNIT) {
                        if (boost::shared_ptr<CharCommandUnit> unit = command->m_unit.lock()) {
                            unit->m_handler(*command);
                        }
                    } else {
                        /* Original behaviour: the loop has no effect in this build. */
                        for (SetAdapter *owner =
                                 SetManager::Instance()->GetAdapters(command->m_comId);
                             owner; owner = owner->m_next) {
                        }
                    }
                }
                delete command;
                deleteCount++;
            }
        }
        if (deleteCount != m_queues[m_currentSet][priority].size()) {
            /* The North American Xbox release reports the two numbers here, as "delete_count" and
             * "Stack Size" (0x502B3). In the GameCube releases only the call of size is left. */
        }
        m_queues[m_currentSet][priority].clear();
    }
    m_currentPriority = PRIORITY_COUNT;
    m_currentSet = m_currentSet == QUEUE_SET_0 ? QUEUE_SET_1 : QUEUE_SET_0;
    m_isUpdating = false;
}

void CharCommandManager::ClearQueue(Priority priority) {
    for (std::vector<CharCommand *>::iterator it = m_queues[m_currentSet][priority].begin();
         it != m_queues[m_currentSet][priority].end(); ++it) {
        delete *it;
    }
    m_queues[m_currentSet][priority].clear();
}

bool CharCommandManager::SendCommand(CharCommand *command, boost::shared_ptr<CharCommandUnit> unit,
                                     u8 setBits, u8 keepBits) {
    if (!m_flags.Test(FLAG_ACCEPTS_COMMANDS)) {
        delete command;
        return false;
    }
    CharCommand &queued = *command;
    queued.m_unit = unit;
    queued.m_flags |= setBits;
    queued.m_flags &= keepBits;
    if (m_isUpdating) {
        if (m_currentSet == QUEUE_SET_0) {
            m_queues[QUEUE_SET_1][command->m_priority].push_back(command);
        } else {
            m_queues[QUEUE_SET_0][command->m_priority].push_back(command);
        }
    } else {
        m_queues[m_currentSet][command->m_priority].push_back(command);
    }
    return true;
}

/* The North American Xbox release reports an error when the priority is not above the current one
 * (0x4FA50). */
void CharCommandManager::Cancel(Priority priority) {
    if (m_currentPriority == PRIORITY_COUNT) {
        ClearQueue(priority);
    } else if (priority > m_currentPriority) {
        ClearQueue(priority);
    }
}

void CharCommandManager::Reset() {
    m_currentPriority = PRIORITY_COUNT;
    for (int set = 0; set < QUEUE_SET_COUNT; set++) {
        for (int priority = 0; priority < PRIORITY_COUNT; priority++) {
            m_queues[set][priority].clear();
        }
    }
    m_isUpdating = false;
    m_currentSet = QUEUE_SET_0;
    m_flags.Reset(FLAG_ACCEPTS_COMMANDS);
}

void CharCommandManager::Finalize() {
    for (int priority = 0; priority < PRIORITY_COUNT; priority++) {
        ClearQueue(static_cast<Priority>(priority));
    }
    Reset();
}

const char *CharCommandManagerTask::s_name = "CharCommandManagerTask";

CharCommandManagerTask::CharCommandManagerTask(Task *parent) : Task(parent) {
    m_name = s_name;
    SetUpdateWhilePaused();
    CharCommandManagerSingleton::Instance()->m_flags.Set(CharCommandManager::FLAG_ACCEPTS_COMMANDS);
}

CharCommandManagerTask::~CharCommandManagerTask() {
    CharCommandManagerSingleton::Instance()->m_flags.Reset(
        CharCommandManager::FLAG_ACCEPTS_COMMANDS);
}

void CharCommandManagerTask::Update(float dt) {
    CharCommandManagerSingleton::Instance()->Update(dt);
}
