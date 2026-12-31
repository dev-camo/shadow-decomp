#ifndef GAME_SYSTEM_TTEXTURECHANGEMANAGER_H
#define GAME_SYSTEM_TTEXTURECHANGEMANAGER_H

#include <dolphin/types.h>
#include <vector>
#include "Game/System/HandleUser.h"
#include "Game/System/Singleton.h"
#include "layout_check.h"

class Task;
struct RpClump;
struct RpMaterial;
struct RpWorld;
struct TextureChangeData;

/* A node of the list of .ADB files that TTextureChangeManager keeps (name inferred; layout from
 * EntryAdsFile, which allocates the 8 bytes, and ReleaseAdsFile, which unlinks and frees it). */
struct TextureChangeNode {
    /* 0x0 */ TextureChangeNode *next;
    /* 0x4 */ TextureChangeData *data;
};
CHECK_SIZEOF(TextureChangeNode, 0x8);

/* An entry of TTextureChangeManager::m_seen: one pointer to a world or a clump (name inferred; the
 * entry's original class is unknown). The game's vector of these calls its fill and copy-backward
 * helpers out of line from insert (USA 0x80050208), as MWCC's level-1 inlining does for a vector of
 * a class type; a vector of void * expands both into insert. Matching workaround: the class is
 * inferred from that result (insert and reserve, 0x80050798, are then instruction-identical); it
 * does not establish the original type. Revisit when the original element type is identified. */
struct SeenObject {
    SeenObject(void *object) : m_object(object) {}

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
    /* Matching workaround: an inferred inline member (name inferred, after those that the end of a
     * stage calls for the other managers). The PS2 release (SLUS-21261) calls Instance() where it
     * is used (see Singleton.h), in StageManager::stageFinalize (0x2FAAE4), and then ReleaseAll.
     * Revisit when a release with a copy turns up. */
    void Finalize() {
        ReleaseAll();
    }
    /* Swaps the byte order of the .ADB file data (the words at 0x0, 0x44 and 0x48, then the pairs
     * of words from 0x4C on, as many as the word at 0x48 counts), appends a node for it at the end
     * of the list and returns the node; returns null when data is null (behaviour from its
     * body). */
    TextureChangeNode *EntryAdsFile(void *data);
    /* Unlinks node from the list and frees its data (FreeMemory) and the node itself; returns true,
     * or false when node is not in the list (name inferred from EntryAdsFile, its counterpart). */
    bool ReleaseAdsFile(TextureChangeNode *node);
    /* Remembers a material and the node whose animation changes its texture for the task that
     * CreateTextureChange creates, at most 31 of them (behaviour from its body). Both material
     * callbacks expand it. In the North American Xbox release it is a function of its own
     * (0x229F0), which gets no manager and names itself in a message. */
    static void addStock(RpMaterial *material, TextureChangeNode *node);
    /* Whether target is in m_seen already; adds it when it is not (behaviour from its body). */
    bool MarkSeen(void *target);
    /* Collects the materials of world whose textures the animations of node's list (the manager's
     * own list when node is null) name, and returns the handle of the TTextureChange task that
     * CreateTextureChange creates for them under parent. Returns the invalid handle when no
     * material matches, or when checkSeen is set and world was seen before (behaviour from its
     * body). */
    Handle CreateTextureChangeForWorld(RpWorld *world, TextureChangeNode *node, const char *name,
                                       bool checkSeen, Task *parent);
    /* The same for the materials of a clump. */
    Handle CreateTextureChangeForClump(RpClump *clump, TextureChangeNode *node, const char *name,
                                       bool checkSeen, Task *parent);
    /* Finishes the TTextureChange task that handle refers to, if it still exists. The handle must
     * refer to a TTextureChange: the cast's result is not checked (behaviour from its body). */
    void FinishTextureChange(Handle handle);
    /* Creates the TTextureChange task for the collected materials and returns its handle, or the
     * invalid handle when there are none (behaviour from its body). */
    Handle CreateTextureChange(const char *name, Task *parent);

    /* 0x0 */ TextureChangeNode *m_first;
    /* 0x4 */ std::vector<SeenObject> m_seen;
};
CHECK_SIZEOF(TTextureChangeManager, 0x10);

typedef Sonicteam::System::Singleton<TTextureChangeManager,
                                     Sonicteam::System::CreateStatic<TTextureChangeManager> >
    TTextureChangeManagerSingleton;

#endif
