#ifndef GAME_UNKMANAGER_80013BC4_H
#define GAME_UNKMANAGER_80013BC4_H

#include <dolphin/types.h>
#include <vector>
#include "Game/HandleUser.h"
#include "Game/Singleton.h"
#include "layout_check.h"

class Task;
struct RpClump;
struct RpWorld;
struct UnkTextureAnimData_8004F0A4;

/* A node of the list that UnkManager_80013BC4 keeps (placeholder name; layout from fn_8004FE88,
 * which allocates the 8 bytes, and fn_8004FE00, which unlinks and frees it). */
struct UnkManagerNode_80013BC4 {
    /* 0x0 */ UnkManagerNode_80013BC4 *next;
    /* 0x4 */ UnkTextureAnimData_8004F0A4 *data;
};
CHECK_SIZEOF(UnkManagerNode_80013BC4, 0x8);

/* The object that ResourceOneFile registers its .ADB files with (placeholder name, after the
 * accessor at USA (GUPE8P) 0x80013BC4, a Singleton<T, CreateStatic<T> >::Instance copy; no RTTI).
 * The word at 0x0 is the first node of its list. The constructor (0x800500E8) clears it and
 * constructs the object at 0x4 (fn_80050130), then calls fn_80050798 on that object with 0x40;
 * the destructor is at 0x80050048. Only the list is mapped. */
/* An entry of UnkManager_80013BC4::m_seen (placeholder name; the original class is unknown): a
 * pointer with an inline assignment and comparison. The game's vector of these calls its fill
 * and copy-backward helpers out of line from insert (USA 0x80050208), which MWCC's level-1
 * inlining does only when the element's assignment is itself an inline function.
 * Matching workaround: the class and its inline assignment are inferred from that inlining
 * result (insert and reserve, 0x80050798, are then instruction-identical); it does not establish
 * the original class or rule out another source form with the same effect. Revisit when the
 * original element type is identified. */
struct UnkSeenEntry_80013BC4 {
    UnkSeenEntry_80013BC4(void *object) : m_object(object) {}
    UnkSeenEntry_80013BC4 &operator=(const UnkSeenEntry_80013BC4 &other) {
        m_object = other.m_object;
        return *this;
    }
    bool operator==(const void *object) const {
        return m_object == object;
    }

    void *m_object;
};

class UnkManager_80013BC4 {
  public:
    UnkManager_80013BC4();
    ~UnkManager_80013BC4();

    /* 0x0 */ UnkManagerNode_80013BC4 *m_first;
    /* 0x4 */ std::vector<UnkSeenEntry_80013BC4> m_seen;
};
CHECK_SIZEOF(UnkManager_80013BC4, 0x10);

typedef Sonicteam::System::Singleton<UnkManager_80013BC4,
                                     Sonicteam::System::CreateStatic<UnkManager_80013BC4> >
    UnkManagerSingleton_80013BC4;

extern "C" {
/* Resets lbl_805E39A0 to -1.0f. */
void fn_8005001C(void);
/* Frees all registered nodes, clears m_seen, and calls fn_8005001C. */
void fn_8004FF84(UnkManager_80013BC4 *manager);
/* Swaps the byte order of the .ADB file data (the words at 0x0, 0x44 and 0x48, then the pairs of
 * words from 0x4C on, as many as the word at 0x48 counts), appends a node for it at the end of
 * the list and returns the node; returns null when data is null (behaviour from its body). */
UnkManagerNode_80013BC4 *fn_8004FE88(UnkManager_80013BC4 *manager, void *data);
/* Unlinks node from the list and frees its data (fn_80049B34) and the node itself; returns true,
 * or false when node is not in the list (behaviour from its body). */
bool fn_8004FE00(UnkManager_80013BC4 *manager, UnkManagerNode_80013BC4 *node);
bool fn_8004FCC8(UnkManager_80013BC4 *manager, void *target);
/* Collects the materials of world whose textures the animations of node's list (the manager's
 * own list when node is null) name, and returns the handle of the TTextureChange task that
 * fn_8004F930 creates for them under parent. Returns the invalid handle when no material matches,
 * or when checkSeen is set and world was seen before (behaviour from its body). */
UnkHandle_80039ED4 fn_8004FB78(UnkManager_80013BC4 *manager, RpWorld *world,
                               UnkManagerNode_80013BC4 *node, const char *name, bool checkSeen,
                               Task *parent);
UnkHandle_80039ED4 fn_8004F9E8(UnkManager_80013BC4 *manager, RpClump *clump,
                               UnkManagerNode_80013BC4 *node, const char *name, bool checkSeen,
                               Task *parent);
/* Finishes the TTextureChange task that handle refers to, if it still exists. manager is not
 * read, and the handle must refer to a TTextureChange: the cast's result is not checked
 * (behaviour from its body). */
void fn_8004F99C(UnkManager_80013BC4 *manager, UnkHandle_80039ED4 handle);
UnkHandle_80039ED4 fn_8004F930(UnkManager_80013BC4 *manager, const char *name, Task *parent);
}

#endif
