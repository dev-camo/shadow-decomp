/* DeltaMorphAnimManagerTask and the registry of named clumps it updates (UnkRegistry_801DE414).
 * File name inferred from the class. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first); the registry's std::map functions come from <map>. */
#include "Game/DeltaMorphAnimManagerTask.h"
#include "Game/Task.h"
#include "Game/UnkRegistry_801DE414.h"
#include "Game/UnkString_8004F888.h"
#include "Game/fn_80037A80.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include <cstring>

/* 0x34 bytes that fn_801DDE9C clears and whose first two words it sets to -1 (placeholder; nothing
 * else in the game reads or writes them, so their layout is not known). */
static s32 lbl_80583860[13];

UnkRegistry_801DE414::UnkRegistry_801DE414() {
    m_clumps.clear();
}

UnkRegistry_801DE414::~UnkRegistry_801DE414() {
    m_clumps.clear();
}

extern "C" {

void fn_801DE1F0(UnkRegistry_801DE414 *registry, float dt) {
    std::map<std::string, UnkClumpEntry_801DE0EC>::iterator it;
    for (it = registry->m_clumps.begin(); it != registry->m_clumps.end(); ++it) {
        fn_80037A48(it->second.m_clump, dt);
    }
}

bool fn_801DE0EC(UnkRegistry_801DE414 *registry, const std::string &name, RpClump *clump) {
    std::map<std::string, UnkClumpEntry_801DE0EC>::iterator it = registry->m_clumps.find(name);
    if (it != registry->m_clumps.end()) {
        it->second.m_count++;
        return false;
    }
    UnkClumpEntry_801DE0EC entry;
    entry.m_clump = clump;
    entry.m_count = 1;
    registry->m_clumps.insert(
        std::map<std::string, UnkClumpEntry_801DE0EC>::value_type(name, entry));
    return true;
}

void fn_801DDFDC(UnkRegistry_801DE414 *registry, const std::string &name) {
    std::map<std::string, UnkClumpEntry_801DE0EC>::iterator it = registry->m_clumps.find(name);
    if (it != registry->m_clumps.end()) {
        it->second.m_count--;
        if (it->second.m_count <= 0) {
            registry->m_clumps.erase(name);
        }
    }
}
}

DeltaMorphAnimManagerTask::~DeltaMorphAnimManagerTask() {}

void DeltaMorphAnimManagerTask::Update(float dt) {
    fn_801DE1F0(UnkRegistry_801DE414Singleton::Instance(), dt);
}

extern "C" void fn_801DDEF0(void) {
    new DeltaMorphAnimManagerTask(UnkTaskManager_8001C4F8::Instance()->GetLayer(0));
}

UnkObject_801DDE9C::UnkObject_801DDE9C() {
    memset(lbl_80583860, 0, sizeof(lbl_80583860));
    lbl_80583860[0] = -1;
    lbl_80583860[1] = -1;
}

const char *DeltaMorphAnimManagerTask::s_name = "DeltaMorphAnimManagerTask";
