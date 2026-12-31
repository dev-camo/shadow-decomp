/* DeltaMorphAnimManagerTask and the manager that it updates. File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first);
 * the manager's std::map functions come from <map>. */
#include "Game/Common/DeltaMorphAnimManagerTask.h"
#include "Game/System/Task.h"
#include "Game/Common/DeltaMorphAnimManager.h"
#include "Game/System/RpAtomicMCC.h"
#include "Game/Common/TaskManager.h"
#include <string>

DeltaMorphAnimManager::DeltaMorphAnimManager() {
    m_clumps.clear();
}

DeltaMorphAnimManager::~DeltaMorphAnimManager() {
    m_clumps.clear();
}

void DeltaMorphAnimManager::Update(float dt) {
    std::map<std::string, DeltaMorphAnimEntry>::iterator it;
    for (it = m_clumps.begin(); it != m_clumps.end(); ++it) {
        AddClumpDMorphTime(it->second.m_clump, dt);
    }
}

bool DeltaMorphAnimManager::Register(std::string name, RpClump *clump) {
    std::map<std::string, DeltaMorphAnimEntry>::iterator it = m_clumps.find(name);
    if (it != m_clumps.end()) {
        it->second.m_count++;
        return false;
    }
    DeltaMorphAnimEntry entry;
    entry.m_clump = clump;
    entry.m_count = 1;
    m_clumps.insert(std::map<std::string, DeltaMorphAnimEntry>::value_type(name, entry));
    return true;
}

void DeltaMorphAnimManager::Unregister(std::string name) {
    std::map<std::string, DeltaMorphAnimEntry>::iterator it = m_clumps.find(name);
    if (it != m_clumps.end()) {
        it->second.m_count--;
        if (it->second.m_count <= 0) {
            m_clumps.erase(name);
        }
    }
}

DeltaMorphAnimManagerTask::~DeltaMorphAnimManagerTask() {}

void DeltaMorphAnimManagerTask::Update(float dt) {
    DeltaMorphAnimManagerSingleton::Instance()->Update(dt);
}

void CreateDeltaMorphAnimManagerTask() {
    new DeltaMorphAnimManagerTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::System));
}

const char *DeltaMorphAnimManagerTask::s_name = "DeltaMorphAnimManagerTask";
