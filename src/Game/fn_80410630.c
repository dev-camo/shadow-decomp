/* Loader of packs of named nodes (the original file name is unknown; every name here is inferred
 * from the code). A pack holds entries, each with a name and a tree of nodes. Loading fixes the
 * byte order of a pack written in the opposite order, relocates the tree links and registers the
 * entry and node names in two name registries; the loaded packs form a list. Definitions are in
 * address order, with automatic inlining one level deep (see configure.py). */
#include <string.h>

#include "Game/fn_804110EC_allocator_hooks.h"
#include "Game/fn_80410630_pack.h"
#include "Game/fn_8042_byte_order.h"

/* The uninitialised globals are laid out last-defined first, so they are listed from the highest
 * address down: the registry of node names, the registry of entry names and the list of loaded
 * packs. */
NameRegistry *g_packNodeNameRegistry;
NameRegistry *g_packEntryNameRegistry;
PackFile *g_packFileList;

/* Returns the id of the entry that the last component of the path names, or 0. */
unsigned int PackFindEntryIdByPath(const char *path) {
    char name[32];

    if (PackExtractBaseName(name, path)) {
        if (g_packEntryNameRegistry != 0) {
            return NameRegistryFind(g_packEntryNameRegistry, name);
        }
        return 0;
    }
    return 0;
}

/* Look up the id registered for a node name and for an entry name. */
unsigned int PackFindNodeIdByName(const char *name) {
    if (g_packNodeNameRegistry != 0) {
        return NameRegistryFind(g_packNodeNameRegistry, name);
    }
    return 0;
}

unsigned int PackFindEntryIdByName(const char *name) {
    if (g_packEntryNameRegistry != 0) {
        return NameRegistryFind(g_packEntryNameRegistry, name);
    }
    return 0;
}

/* Matching workaround: a macro for the same reason as NEEDS_BYTE_SWAP. Measured with an inline
 * function: this object has 697 instructions instead of the original's 687. Revisit with
 * NEEDS_BYTE_SWAP.
 *
 * The entry that follows an entry and its nodes. */
#define NEXT_ENTRY(entry)                                                                          \
    ((PackEntry *)((char *)((entry) + 1) + (entry)->info.nodeCount * sizeof(PackNode)))

/* Returns the entry with the given id, or 0 (the helper name is inferred). */
static inline PackEntry *FindEntry(unsigned int id) {
    PackFile *pack = g_packFileList;

    /* The original returns early on an empty list before the loop, which tests the head again
     * (PackFindEntryInfo+0x04: cmplwi, bne, li r4,0 and a branch to the end). */
    if (pack == 0) {
        return 0;
    }
    for (; pack != 0; pack = pack->next) {
        PackEntry *entry = pack->entries.entries;
        int index;

        for (index = 0; index < pack->entryCount; index++) {
            if (id == entry->info.id) {
                return entry;
            }
            entry = NEXT_ENTRY(entry);
        }
    }
    return 0;
}

/* Returns the information of the entry with the given id, or 0. */
PackEntryInfo *PackFindEntryInfo(unsigned int id) {
    PackEntry *found = FindEntry(id);

    if (found != 0) {
        return &found->info;
    }
    return 0;
}

/* Destroys the two name registries. */
void PackShutdown(void) {
    if (g_packEntryNameRegistry != 0) {
        NameRegistryDestroy(g_packEntryNameRegistry);
        g_packEntryNameRegistry = 0;
    }
    if (g_packNodeNameRegistry != 0) {
        NameRegistryDestroy(g_packNodeNameRegistry);
        g_packNodeNameRegistry = 0;
    }
}

/* Creates the two name registries. The game's only caller passes four values that this function
 * does not use. */
void PackInit(int arg0, int arg1, int arg2, int arg3) {
    g_packEntryNameRegistry = NameRegistryCreate();
    g_packNodeNameRegistry = NameRegistryCreate();
}

/* Unloads the pack with the given id: unlists it, drops the registrations of its entries and nodes
 * and hands the pack to its release function (the data when the header was allocated by
 * PackLoadEntry, otherwise the pack itself). */
void PackUnload(unsigned int id) {
    int index;
    PackFile *pack;
    PackEntry *entry;
    PackFile *previous;
    void (*release)(void *);

    if (g_packFileList == 0) {
        return;
    }

    previous = 0;
    pack = g_packFileList;
    while (pack != 0) {
        if (pack->id == id) {
            if (previous != 0) {
                previous->next = pack->next;
            } else {
                g_packFileList = pack->next;
            }

            entry = pack->entries.entries;
            for (index = 0; index < pack->entryCount; index++) {
                PackUnregisterNodeTree(entry, (PackNode *)(entry + 1));
                NameRegistryRelease(g_packEntryNameRegistry, entry->info.name, entry->info.id);
                entry = NEXT_ENTRY(entry);
            }

            release = pack->release;
            if (pack->ownsHeader) {
                if (release != 0) {
                    release(pack->entries.entries);
                }
                MotionFree(pack);
            } else if (release != 0) {
                release(pack);
            }
            return;
        }
        previous = pack;
        pack = pack->next;
    }
}

/* Loads a pack file, whose header is at its start; returns the id of the pack, or 0. */
unsigned int PackLoadFile(void *file, void (*release)(void *)) {
    PackFile *pack = file;

    if (pack == 0) {
        return 0;
    }

    if (NEEDS_BYTE_SWAP(pack->byteOrderFlag)) {
        MotionSwapBytes32(&pack->entryCount, &pack->entryCount, 1);
        MotionSwapBytes32(&pack->id, &pack->id, 1);
        MotionSwapBytes32(&pack->entries, &pack->entries, 1);
        MotionSwapBytes32(&pack->next, &pack->next, 1);
    }
    pack->entries.entries = (PackEntry *)(pack->entries.offset + (unsigned int)pack);
    pack->release = release;

    if (PackRegisterFile(pack)) {
        return pack->id;
    }
    return 0;
}

/* Loads one entry that has no pack header, allocating a header for it; returns the id of the pack,
 * or 0. */
unsigned int PackLoadEntry(PackEntry *entry, void (*release)(void *)) {
    PackFile *pack = MotionCalloc(1, sizeof(PackFile));

    pack->entryCount = 1;
    pack->ownsHeader = 1;
    if (MotionGetByteOrder()) {
        pack->byteOrderFlag = 1;
    }
    pack->release = release;
    pack->entries.entries = entry;

    if (!PackRegisterFile(pack)) {
        MotionFree(pack);
        return 0;
    }
    return pack->id;
}

/* Fixes the byte order of an entry header; returns 0 for a version below 4. */
static inline int FixEntryHeader(PackEntry *entry) {
    if (entry->version >= 4) {
        if (NEEDS_BYTE_SWAP(entry->byteOrderFlag)) {
            MotionSwapBytes32(&entry->info.id, &entry->info.id, 1);
            MotionSwapBytes16(&entry->info.value04, &entry->info.value04, 1);
            MotionSwapBytes16(&entry->info.nodeCount, &entry->info.nodeCount, 1);
            MotionSwapBytes32(&entry->info.value08, &entry->info.value08, 1);
        }
        return 1;
    }
    return 0;
}

/* Registers the entries of a pack and their nodes, then appends the pack to the list of loaded
 * packs. Returns 0 when an entry is invalid or none could be registered. */
int PackRegisterFile(PackFile *pack) {
    int index;
    PackEntry *entry = pack->entries.entries;

    pack->id = 0;
    for (index = 0; index < pack->entryCount; index++) {
        if (!FixEntryHeader(entry)) {
            return 0;
        }
        entry->info.id = NameRegistryRegister(g_packEntryNameRegistry, entry->info.name);
        if (entry->info.id != 0) {
            pack->id = entry->info.id;
        }
        PackRelocateNodeTree(entry, (PackNode *)(entry + 1));
        entry = NEXT_ENTRY(entry);
    }
    if (pack->id == 0) {
        return 0;
    }

    if (g_packFileList != 0) {
        PackFile *last = g_packFileList;

        while (last->next != 0) {
            last = last->next;
        }
        last->next = pack;
    } else {
        g_packFileList = pack;
    }
    return 1;
}

/* Copies the last component of the path, up to its first '.' and its first '_', into name when
 * that is shorter than the 32 bytes of name, and returns whether it did. */
int PackExtractBaseName(char *name, const char *path) {
    char buffer[256];
    const char *separator = "/";
    char *p;

    /* Matching workaround: the scan runs on rest, and path is reassigned from it after each match
     * instead of serving as the scan pointer itself. With path alone, the register copies of the
     * two parameters swap and the loop branch moves (b 0x5B8 becomes b 0x5B0). Revisit when the
     * original's loop form is found. */
    const char *rest = path;

    while ((p = strstr(rest, separator)) != 0) {
        rest = p + strlen(separator);
        path = rest;
    }
    strcpy(buffer, path);

    p = strstr(buffer, ".");
    if (p != 0) {
        *p = 0;
    }
    p = strstr(buffer, "_");
    if (p != 0) {
        *p = 0;
    }

    /* Matching workaround: the scratch pointer p, which held the strstr results, is pointed at
     * buffer for the last two calls. The target keeps both the strstr result of the loop (mr.
     * r31,r3) and buffer's address (addi r31,r1,8) in the same callee-saved register. The natural
     * forms all differ: naming buffer in the calls recomputes the address at each call and makes
     * PackExtractBaseName one word short; a separate pointer to buffer differs too (declared up
     * front it changes the code from object offset 0x5A0 on, assigned here it takes another
     * register); an inline helper taking name and buffer recomputes the address (addi r3,r1,8 and
     * addi r4,r1,8) at each use. Revisit when the original's local layout is found. */
    p = buffer;
    if (strlen(p) < 32) {
        strcpy(name, p);
        return 1;
    }
    return 0;
}

/* Drops the registrations of a node and of its descendants. The first parameter is not used. */
void PackUnregisterNodeTree(PackEntry *entry, PackNode *node) {
    NameRegistryRelease(g_packNodeNameRegistry, node->name, node->id);
    if (node->first.node != 0) {
        PackUnregisterNodeTree(entry, node->first.node);
    }
    if (node->second.node != 0) {
        PackUnregisterNodeTree(entry, node->second.node);
    }
}

/* Fixes the byte order of a node, registers its name and does the same for its descendants, whose
 * links it relocates on the way. */
void PackRelocateNodeTree(PackEntry *entry, PackNode *node) {
    if (NEEDS_BYTE_SWAP(entry->byteOrderFlag)) {
        MotionSwapBytes32(&node->id, &node->id, 1);
        MotionSwapBytes16(&node->values[0], &node->values[0], 1);
        MotionSwapBytes16(&node->values[1], &node->values[1], 1);
        MotionSwapBytes16(&node->values[2], &node->values[2], 1);
        MotionSwapBytes16(&node->values[3], &node->values[3], 1);
        MotionSwapBytes16(&node->values[4], &node->values[4], 1);
        MotionSwapBytes32(node->rows[0], node->rows[0], 4);
        MotionSwapBytes32(node->rows[1], node->rows[1], 4);
        MotionSwapBytes32(node->rows[2], node->rows[2], 4);
        MotionSwapBytes32(&node->first, &node->first, 1);
        MotionSwapBytes32(&node->second, &node->second, 1);
    }
    NameRegistryRegisterWithId(g_packNodeNameRegistry, node->name, node->id);

    if (node->first.offset != 0) {
        node->first.node = (PackNode *)(node->first.offset + (unsigned int)entry);
        PackRelocateNodeTree(entry, node->first.node);
    }
    if (node->second.offset != 0) {
        node->second.node = (PackNode *)(node->second.offset + (unsigned int)entry);
        PackRelocateNodeTree(entry, node->second.node);
    }
}
