#ifndef GAME_SYSTEM_TDESTROYMANAGER_H
#define GAME_SYSTEM_TDESTROYMANAGER_H

#include "Game/System/Task.h"
#include "layout_check.h"
#include <vector>

struct RpClump;
struct RpWorld;
struct RwTexDictionary;

/* The task that destroys queued RenderWare objects (class name from RTTI; its task name is
 * "TDestoryManager", as spelled in the game). Each update destroys the first queued entry; the
 * destructor destroys all of them. On the GameCube nothing adds an entry, because
 * DestroyTexDictionary does without the queue. Defined in TDestroyManager.cpp. */
class TDestroyManager : public Task {
  public:
    /* One queued object: the first non-null pointer is destroyed. "Entry" is the word of the text
     * for DestroyTexDictionary. The field names are inferred from the functions DestroyNext passes
     * them to. */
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
    /* Destroy an object that is not null (unchecked; the callers test it) and return true. Nothing
     * reads the file and the line of the call. The names are inferred, and so is that they belong
     * to the class: in the PS2 release (SLUS-21261) and the North American Xbox release
     * DestroyTexDictionary (0x463C10, 0x19290) uses s_instance and m_entries. There it only queues
     * the dictionary, or destroys it at once and returns false when there is no manager. A text for
     * that case says that no entry for the release could be made. */
    static bool DestroyWorld(RpWorld *world, const char *file, int line);
    static bool DestroyTexDictionary(RwTexDictionary *texDict, const char *file, int line);

    /* The one manager (name inferred): set by the constructor, cleared by the destructor. */
    static TDestroyManager *s_instance;

    /* 0x28 */ std::vector<Entry> m_entries;
};
CHECK_SIZEOF(TDestroyManager::Entry, 0xC);
CHECK_SIZEOF(TDestroyManager, 0x38);

#endif
