/* The loader of the bone files (the original file name is unknown; the names are inferred, see
 * fn_80410630_pack.h). Loading fixes the byte order of a file written in the opposite order,
 * relocates the links of the nodes and registers the names of the bones and of the nodes in two
 * name registries; the loaded packs form a list. Definitions are in address order, with automatic
 * inlining one level deep (see configure.py). */
#include <string.h>

#include "Game/fn_804110EC_allocator_hooks.h"
#include "Game/fn_80410630_pack.h"
#include "Game/fn_8042_byte_order.h"

/* The uninitialised globals are laid out last-defined first, so they are listed from the highest
 * address down: the registry of the nodes' names, the registry of the bones' names and the list of
 * the loaded packs. */
NameRegistry *g_boneNodeNameRegistry;
NameRegistry *g_boneNameRegistry;
BonePack *g_bonePackList;

/* Returns the id of the bones that the last component of the path names, or 0. */
unsigned int BoneFindIdByPath(const char *path) {
    char name[32];

    if (BoneExtractBaseName(name, path)) {
        if (g_boneNameRegistry != 0) {
            return NameRegistryFind(g_boneNameRegistry, name);
        }
        return 0;
    }
    return 0;
}

/* Look up the id registered for the name of a node and for the name of the bones of a model. */
unsigned int BoneFindNodeIdByName(const char *name) {
    if (g_boneNodeNameRegistry != 0) {
        return NameRegistryFind(g_boneNodeNameRegistry, name);
    }
    return 0;
}

unsigned int BoneFindIdByName(const char *name) {
    if (g_boneNameRegistry != 0) {
        return NameRegistryFind(g_boneNameRegistry, name);
    }
    return 0;
}

/* Matching workaround: a macro for the same reason as NEEDS_BYTE_SWAP. Measured with an inline
 * function: this object has 697 instructions instead of the original's 687. Revisit with
 * NEEDS_BYTE_SWAP.
 *
 * The bones that follow in a pack, behind the nodes of the given ones. */
#define NEXT_BONES(bones)                                                                          \
    ((BoneData *)((char *)((bones) + 1) + (bones)->info.nodeCount * sizeof(BoneNode)))

/* Returns the bones with the given id, or 0 (the helper name is inferred). */
static inline BoneData *FindBones(unsigned int id) {
    BonePack *pack = g_bonePackList;

    /* The original returns early on an empty list before the loop, which tests the head again
     * (BoneFindInfo+0x04: cmplwi, bne, li r4,0 and a branch to the end). */
    if (pack == 0) {
        return 0;
    }
    for (; pack != 0; pack = pack->next) {
        BoneData *bones = pack->bones.data;
        int index;

        for (index = 0; index < pack->count; index++) {
            if (id == bones->info.id) {
                return bones;
            }
            bones = NEXT_BONES(bones);
        }
    }
    return 0;
}

/* Returns the information of the bones with the given id, or 0. */
BoneInfo *BoneFindInfo(unsigned int id) {
    BoneData *found = FindBones(id);

    if (found != 0) {
        return &found->info;
    }
    return 0;
}

/* Destroys the two name registries. */
void BoneShutdown(void) {
    if (g_boneNameRegistry != 0) {
        NameRegistryDestroy(g_boneNameRegistry);
        g_boneNameRegistry = 0;
    }
    if (g_boneNodeNameRegistry != 0) {
        NameRegistryDestroy(g_boneNodeNameRegistry);
        g_boneNodeNameRegistry = 0;
    }
}

/* Creates the two name registries. The game's only caller passes four values that this function
 * does not use. */
void BoneInit(int arg0, int arg1, int arg2, int arg3) {
    g_boneNameRegistry = NameRegistryCreate();
    g_boneNodeNameRegistry = NameRegistryCreate();
}

/* Unloads the pack with the given id: unlists it, drops the registrations of its bones and nodes
 * and hands the pack to its release function (the data when the header was allocated by
 * BoneLoadData, otherwise the pack itself). */
void BoneUnload(unsigned int id) {
    int index;
    BonePack *pack;
    BoneData *bones;
    BonePack *previous;
    void (*release)(void *);

    if (g_bonePackList == 0) {
        return;
    }

    previous = 0;
    pack = g_bonePackList;
    while (pack != 0) {
        if (pack->id == id) {
            if (previous != 0) {
                previous->next = pack->next;
            } else {
                g_bonePackList = pack->next;
            }

            bones = pack->bones.data;
            for (index = 0; index < pack->count; index++) {
                BoneUnregisterNodeTree(bones, (BoneNode *)(bones + 1));
                NameRegistryRelease(g_boneNameRegistry, bones->info.name, bones->info.id);
                bones = NEXT_BONES(bones);
            }

            release = pack->release;
            if (pack->ownsHeader) {
                if (release != 0) {
                    release(pack->bones.data);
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

/* Loads a .BOP file; returns the id of the pack, or 0. */
unsigned int BoneLoadPack(void *file, void (*release)(void *)) {
    BonePack *pack = file;

    if (pack == 0) {
        return 0;
    }

    if (NEEDS_BYTE_SWAP(pack->byteOrderFlag)) {
        MotionSwapBytes32(&pack->count, &pack->count, 1);
        MotionSwapBytes32(&pack->id, &pack->id, 1);
        MotionSwapBytes32(&pack->bones, &pack->bones, 1);
        MotionSwapBytes32(&pack->next, &pack->next, 1);
    }
    pack->bones.data = (BoneData *)(pack->bones.offset + (unsigned int)pack);
    pack->release = release;

    if (BoneRegisterPack(pack)) {
        return pack->id;
    }
    return 0;
}

/* Loads a .BON file, allocating the header of a pack for it; returns the id of the bones, or 0. */
unsigned int BoneLoadData(BoneData *bones, void (*release)(void *)) {
    BonePack *pack = MotionCalloc(1, sizeof(BonePack));

    pack->count = 1;
    pack->ownsHeader = 1;
    if (MotionGetByteOrder()) {
        pack->byteOrderFlag = 1;
    }
    pack->release = release;
    pack->bones.data = bones;

    if (!BoneRegisterPack(pack)) {
        MotionFree(pack);
        return 0;
    }
    return pack->id;
}

/* Fixes the byte order of the header of bones; returns 0 for a version below 4. */
static inline int FixBoneHeader(BoneData *bones) {
    if (bones->version >= 4) {
        if (NEEDS_BYTE_SWAP(bones->byteOrderFlag)) {
            MotionSwapBytes32(&bones->info.id, &bones->info.id, 1);
            MotionSwapBytes16(&bones->info.boneType, &bones->info.boneType, 1);
            MotionSwapBytes16(&bones->info.nodeCount, &bones->info.nodeCount, 1);
            MotionSwapBytes32(&bones->info.referenceLength, &bones->info.referenceLength, 1);
        }
        return 1;
    }
    return 0;
}

/* Registers the bones of a pack and their nodes, then appends the pack to the list of the loaded
 * packs. Returns 0 when some have a version below 4 or none could be registered. */
int BoneRegisterPack(BonePack *pack) {
    int index;
    BoneData *bones = pack->bones.data;

    pack->id = 0;
    for (index = 0; index < pack->count; index++) {
        if (!FixBoneHeader(bones)) {
            return 0;
        }
        bones->info.id = NameRegistryRegister(g_boneNameRegistry, bones->info.name);
        if (bones->info.id != 0) {
            pack->id = bones->info.id;
        }
        BoneRelocateNodeTree(bones, (BoneNode *)(bones + 1));
        bones = NEXT_BONES(bones);
    }
    if (pack->id == 0) {
        return 0;
    }

    if (g_bonePackList != 0) {
        BonePack *last = g_bonePackList;

        while (last->next != 0) {
            last = last->next;
        }
        last->next = pack;
    } else {
        g_bonePackList = pack;
    }
    return 1;
}

/* Copies the last component of the path, up to its first '.' and its first '_', into name when
 * that is shorter than the 32 bytes of name, and returns whether it did. */
int BoneExtractBaseName(char *name, const char *path) {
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
     * BoneExtractBaseName one word short; a separate pointer to buffer differs too (declared up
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
void BoneUnregisterNodeTree(BoneData *bones, BoneNode *node) {
    NameRegistryRelease(g_boneNodeNameRegistry, node->name, node->id);
    if (node->child.node != 0) {
        BoneUnregisterNodeTree(bones, node->child.node);
    }
    if (node->sibling.node != 0) {
        BoneUnregisterNodeTree(bones, node->sibling.node);
    }
}

/* Fixes the byte order of a node, registers its name and does the same for its descendants, whose
 * links it relocates on the way. */
void BoneRelocateNodeTree(BoneData *bones, BoneNode *node) {
    if (NEEDS_BYTE_SWAP(bones->byteOrderFlag)) {
        MotionSwapBytes32(&node->id, &node->id, 1);
        MotionSwapBytes16(&node->type, &node->type, 1);
        MotionSwapBytes16(&node->curveFlags, &node->curveFlags, 1);
        MotionSwapBytes16(&node->field_0x08, &node->field_0x08, 1);
        MotionSwapBytes16(&node->mirrorFlags, &node->mirrorFlags, 1);
        MotionSwapBytes16(&node->rotationType, &node->rotationType, 1);
        MotionSwapBytes32(node->translation, node->translation, 4);
        MotionSwapBytes32(node->rotation, node->rotation, 4);
        MotionSwapBytes32(node->scale, node->scale, 4);
        MotionSwapBytes32(&node->child, &node->child, 1);
        MotionSwapBytes32(&node->sibling, &node->sibling, 1);
    }
    NameRegistryRegisterWithId(g_boneNodeNameRegistry, node->name, node->id);

    if (node->child.offset != 0) {
        node->child.node = (BoneNode *)(node->child.offset + (unsigned int)bones);
        BoneRelocateNodeTree(bones, node->child.node);
    }
    if (node->sibling.offset != 0) {
        node->sibling.node = (BoneNode *)(node->sibling.offset + (unsigned int)bones);
        BoneRelocateNodeTree(bones, node->sibling.node);
    }
}
