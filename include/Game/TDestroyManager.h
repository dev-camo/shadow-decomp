#ifndef GAME_TDESTROYMANAGER_H
#define GAME_TDESTROYMANAGER_H

#include "Game/Task.h"
#include "layout_check.h"
#include <vector>

struct RpClump;
struct RpWorld;
struct RwTexDictionary;

/* The task that destroys queued RenderWare objects (class name from RTTI; its task name is
 * "TDestoryManager", as spelled in the game). Each update destroys the first queued entry; the
 * destructor destroys all of them. The game's code has no function that adds an entry. Defined in
 * Game/TDestroyManager.cpp. */
class TDestroyManager : public Task {
  public:
    /* One queued object (placeholder name): the first non-null pointer is destroyed. The field
     * names are inferred from the functions DestroyNext passes them to. */
    struct Entry {
        /* 0x0 */ RpWorld *world;
        /* 0x4 */ RpClump *clump;
        /* 0x8 */ RwTexDictionary *texDict;
    };

    TDestroyManager(Task *parent);
    virtual ~TDestroyManager();
    /* Destroys the first entry (behaviour from its body). */
    virtual void Update(float dt);

    /* Destroys the first entry and removes it; returns false when there is none (name inferred
     * from its body). */
    bool DestroyNext();
    /* When the manager exists, destroys all entries and returns true; otherwise returns false
     * (name inferred from its body). */
    static bool DestroyAll();

    /* The one manager (name inferred): set by the constructor, cleared by the destructor. */
    static TDestroyManager *s_instance;

    /* 0x28 */ std::vector<Entry> m_entries;
};
CHECK_SIZEOF(TDestroyManager::Entry, 0xC);
CHECK_SIZEOF(TDestroyManager, 0x38);

extern "C" {
/* Destroys txd with RasterCacheDestroyTexDictionary at once and returns true (behaviour from its
 * body). The callers in LandManager.cpp also pass their file name and line, which this function
 * ignores; the bool return type is inferred. txd must not be null (the callers check). */
bool fn_80043A40(RwTexDictionary *txd, const char *file, int line);
/* Destroys world with RpWorldDestroy at once and returns true, ignoring file and line, as
 * fn_80043A40 does. world must not be null (the callers check). */
bool fn_80043A64(RpWorld *world, const char *file, int line);
}

#endif
