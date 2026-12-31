#ifndef GAME_RESOURCE_RESOURCEMANAGER_H
#define GAME_RESOURCE_RESOURCEMANAGER_H

#include <map>
#include "Game/Resource/Resource.h"
#include "Game/Resource/ResourceKey.h"
#include "Game/System/Singleton.h"
#include "layout_check.h"

/* The resource manager (class name inferred from its task, ResourceManagerTask; it has no RTTI).
 * It keeps the loaded resources by key in a map; the task advances their loading every frame.
 * Method names are inferred from their bodies (USA (GUPE8P) 0x800122D4-0x80012A30 and
 * 0x80012B58/0x80012C90). The lookups (GetCameraMotion, GetMotionId, GetBoneId and GetData) return
 * zero when key is absent; the resource stored under a key must be live. A successful Register
 * gives the manager the resource, and Remove deletes it. */
class ResourceManager : public Sonicteam::System::Singleton<ResourceManager> {
  public:
    /* Both empty the map and clear the two counters. Emptying frees only the map's nodes: the
     * destructor does not release or delete resources still registered. */
    ResourceManager();
    ~ResourceManager();

    /* Returns the loading state of the resource under key, or LOAD_FAILED when key is absent. */
    Resource::LoadState GetLoadState(int key);
    /* Returns the camera motion of the resource's file with that index. */
    KeyFrameMotion *GetCameraMotion(int key, int index);
    /* Return the motion id of the resource's file with that name or index. */
    unsigned int GetMotionId(int key, const char *name);
    unsigned int GetMotionId(int key, int index);
    /* Returns the bone id of the resource's file with that index. For a ResourceOneFile the file is
     * number index - TOneFile::FIRST_FILE, and the result is the id that BoneLoadData or
     * BoneLoadPack returned when the file was loaded, or zero when it is not a file of bones. The
     * BossMotion task's object passes it to stMtnCreatePlayWork as the id (0x8017A6F0).
     * EnemyRender::Create passes a nonzero id through EnemyRender::Init to EnemyMotion::Init, which
     * calls stMtnCreatePlayWork if it has no control yet. */
    unsigned int GetBoneId(int key, int index);
    /* Return the data of the resource's file with that name or index. The data's type depends on
     * the file's kind; callers cast it to the type they expect. */
    void *GetData(int key, const char *name);
    void *GetData(int key, int index);
    /* Releases the resource under key, deletes it and removes the key; does nothing when key is
     * absent. */
    void Remove(int key);
    /* Registers resource under the first absent key of the 100 from m_firstFreeKey on, adds 1 to
     * the loading count and returns the key, or returns -1 when all 100 are taken. On -1 the
     * resource stays with the caller. */
    int Register(Resource *resource);
    /* Registers resource under key when key is absent, adds 1 to the loading count and returns
     * true; returns false when key is taken, leaving resource with the caller. */
    bool Register(int key, Resource *resource);
    /* Advances every resource whose state is not LOAD_FINISHED and counts them. */
    void Update(float dt);

    /* Matching workaround: IsLoading and SetFirstFreeKey are inferred inline members (names
     * inferred). The PS2 release (SLUS-21261) calls Instance() where they are used (see
     * Singleton.h), in SetManager::Update (0x2DAA24) and InitializeGame (0x2CD088). Revisit when a
     * release with a copy turns up. */
    bool IsLoading() const {
        return m_loadingCount != 0;
    }
    void SetFirstFreeKey(int key) {
        m_firstFreeKey = key;
    }

    /* 0x00 */ std::map<int, Resource *> m_resources;
    /* 0x10 */ int m_loadingCount;
    /* The first key that Register(Resource *) tries. The game sets it to RESOURCE_KEY_COUNT at
     * start-up (InitializeGame). */
    /* 0x14 */ int m_firstFreeKey;
};
CHECK_SIZEOF(ResourceManager, 0x18);

#endif
