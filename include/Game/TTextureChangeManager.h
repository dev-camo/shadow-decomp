#ifndef GAME_TTEXTURECHANGEMANAGER_H
#define GAME_TTEXTURECHANGEMANAGER_H

#include <dolphin/types.h>
#include <vector>
#include "Game/HandleUser.h"
#include "Game/Singleton.h"
#include "layout_check.h"

class Task;
struct RpClump;
struct RpMaterial;
struct RpWorld;
struct UnkTextureAnimData_8004F0A4;

/* A node of the list that TTextureChangeManager keeps (the node's name is a placeholder; layout
 * from EntryAdsFile, which allocates the 8 bytes, and ReleaseAdsFile, which unlinks and frees
 * it). */
struct UnkManagerNode_80013BC4 {
    /* 0x0 */ UnkManagerNode_80013BC4 *next;
    /* 0x4 */ UnkTextureAnimData_8004F0A4 *data;
};
CHECK_SIZEOF(UnkManagerNode_80013BC4, 0x8);

/* An entry of TTextureChangeManager::m_seen (placeholder name; the entry's original class is
 * unknown): one pointer. The game's vector of these calls its fill and copy-backward helpers out of
 * line from insert (USA 0x80050208), as MWCC's level-1 inlining does for a vector of a class type;
 * a vector of void * expands both into insert. Matching workaround: the class is inferred from that
 * result (insert and reserve, 0x80050798, are then instruction-identical); it does not establish
 * the original type. Revisit when the original element type is identified. */
struct UnkSeenEntry_80013BC4 {
    UnkSeenEntry_80013BC4(void *object) : m_object(object) {}

    void *m_object;
};

/* The object that ResourceOneFile registers its .ADB files with. The North American Xbox release
 * names the class and EntryAdsFile in a message of the function at 0x22A90; the class has no RTTI.
 * Its accessor at USA (GUPE8P) 0x80013BC4 is a Singleton<T, CreateStatic<T> >::Instance copy. The
 * word at 0x0 is the first node of its list. The constructor (0x800500E8) clears it and constructs
 * the vector at 0x4, then reserves 0x40 entries in it (reserve at 0x80050798); the destructor is at
 * 0x80050048. The names of the functions other than EntryAdsFile and addStock are inferred. */
class TTextureChangeManager {
  public:
    TTextureChangeManager();
    ~TTextureChangeManager();

    /* Frees all registered nodes, clears m_seen, and calls ResetTextureChangeTime. */
    void ReleaseAll();
    /* Swaps the byte order of the .ADB file data (the words at 0x0, 0x44 and 0x48, then the pairs
     * of words from 0x4C on, as many as the word at 0x48 counts), appends a node for it at the end
     * of the list and returns the node; returns null when data is null (behaviour from its
     * body). */
    UnkManagerNode_80013BC4 *EntryAdsFile(void *data);
    /* Unlinks node from the list and frees its data (FreeMemory) and the node itself; returns true,
     * or false when node is not in the list (name inferred from EntryAdsFile, its counterpart). */
    bool ReleaseAdsFile(UnkManagerNode_80013BC4 *node);
    /* Remembers a material and the node whose animation changes its texture for the task that
     * CreateTextureChange creates, at most 31 of them (behaviour from its body). Both material
     * callbacks expand it. In the North American Xbox release it is a function of its own
     * (0x229F0), which gets no manager and names itself in a message. */
    static void addStock(RpMaterial *material, UnkManagerNode_80013BC4 *node);
    /* Whether target is in m_seen already; adds it when it is not (behaviour from its body). */
    bool MarkSeen(void *target);
    /* Collects the materials of world whose textures the animations of node's list (the manager's
     * own list when node is null) name, and returns the handle of the TTextureChange task that
     * CreateTextureChange creates for them under parent. Returns the invalid handle when no
     * material matches, or when checkSeen is set and world was seen before (behaviour from its
     * body). */
    UnkHandle_80039ED4 CreateTextureChangeForWorld(RpWorld *world, UnkManagerNode_80013BC4 *node,
                                                   const char *name, bool checkSeen, Task *parent);
    /* The same for the materials of a clump. */
    UnkHandle_80039ED4 CreateTextureChangeForClump(RpClump *clump, UnkManagerNode_80013BC4 *node,
                                                   const char *name, bool checkSeen, Task *parent);
    /* Finishes the TTextureChange task that handle refers to, if it still exists. The handle must
     * refer to a TTextureChange: the cast's result is not checked (behaviour from its body). */
    void FinishTextureChange(UnkHandle_80039ED4 handle);
    /* Creates the TTextureChange task for the collected materials and returns its handle, or the
     * invalid handle when there are none (behaviour from its body). */
    UnkHandle_80039ED4 CreateTextureChange(const char *name, Task *parent);

    /* 0x0 */ UnkManagerNode_80013BC4 *m_first;
    /* 0x4 */ std::vector<UnkSeenEntry_80013BC4> m_seen;
};
CHECK_SIZEOF(TTextureChangeManager, 0x10);

typedef Sonicteam::System::Singleton<TTextureChangeManager,
                                     Sonicteam::System::CreateStatic<TTextureChangeManager> >
    TTextureChangeManagerSingleton;

#endif
