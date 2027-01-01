/* TDestroyManager (class name from RTTI): the task that destroys queued RenderWare objects. File
 * name inferred from the class, without its T (see VehicleCar.cpp). Definitions are in reverse
 * address order (deferred inlining emits the last definition first). */
#include "Game/System/DestroyManager.h"
#include "Game/System/RasterCache.h"
#include "rw/rpworld.h"

TDestroyManager *TDestroyManager::s_instance;

bool TDestroyManager::DestroyWorld(RpWorld *world, const char *file, int line) {
    RpWorldDestroy(world);
    return true;
}

bool TDestroyManager::DestroyTexDictionary(RwTexDictionary *texDict, const char *file, int line) {
    RasterCacheDestroyTexDictionary(texDict);
    return true;
}

TDestroyManager::TDestroyManager(Task *parent) : Task(parent) {
    m_name = "TDestoryManager";
    s_instance = this;
    SetUpdateWhilePaused();
}

TDestroyManager::~TDestroyManager() {
    DestroyAll();
    s_instance = NULL;
}

void TDestroyManager::Update(float dt) {
    DestroyNext();
}

bool TDestroyManager::DestroyNext() {
    if (m_entries.empty()) {
        return false;
    }

    std::vector<Entry>::iterator entry = m_entries.begin();
    if (entry->world) {
        RpWorldDestroy(entry->world);
    } else if (entry->clump) {
        /* A clump is destroyed only when it is in a world; one outside a world is dropped from the
         * queue without being destroyed. */
        RpWorld *world = RpClumpGetWorld(entry->clump);
        if (world) {
            RpWorldRemoveClump(world, entry->clump);
            RpClumpDestroy(entry->clump);
        }
    } else if (entry->texDict) {
        RasterCacheDestroyTexDictionary(entry->texDict);
    }
    m_entries.erase(entry);
    return true;
}

bool TDestroyManager::DestroyAll() {
    if (s_instance) {
        while (s_instance->DestroyNext()) {
        }
        return true;
    }
    return false;
}
