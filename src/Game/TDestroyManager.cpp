/* TDestroyManager (class name from RTTI): the task that destroys queued RenderWare objects, and
 * two functions that destroy a texture dictionary or a world at once. Definitions are in reverse
 * address order (deferred inlining emits the last definition first). */
#include "Game/TDestroyManager.h"
#include "Game/UnkRasterCache_802E0514.h"
#include "rw/rpworld.h"

TDestroyManager *TDestroyManager::s_instance;

bool fn_80043A64(RpWorld *world, const char *file, int line) {
    RpWorldDestroy(world);
    return true;
}

bool fn_80043A40(RwTexDictionary *txd, const char *file, int line) {
    RasterCacheDestroyTexDictionary(txd);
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
    if (entry->world != NULL) {
        RpWorldDestroy(entry->world);
    } else if (entry->clump != NULL) {
        /* A clump is destroyed only when it is in a world; one outside a world is dropped from the
         * queue without being destroyed. */
        RpWorld *world = RpClumpGetWorld(entry->clump);
        if (world != NULL) {
            RpWorldRemoveClump(world, entry->clump);
            RpClumpDestroy(entry->clump);
        }
    } else if (entry->texDict != NULL) {
        RasterCacheDestroyTexDictionary(entry->texDict);
    }
    m_entries.erase(entry);
    return true;
}

bool TDestroyManager::DestroyAll() {
    if (s_instance != NULL) {
        while (s_instance->DestroyNext()) {
        }
        return true;
    }
    return false;
}
