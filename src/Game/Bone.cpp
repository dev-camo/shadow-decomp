/* The bones of the models (the original file name is unknown; the names are inferred). */
#include <cstdint>
#include <cstring>

#include "Game/Bone.h"
#include "Game/fn_8042_byte_order.h"
#include "Game/fn_804110EC_allocator_hooks.h"
#include "Game/fn_8042_name_registry.h"

/* The loaded packs form a list. */
static BonePack *s_bonePacks;
static NameRegistry *s_boneNames;
static NameRegistry *s_nodeNames;

/* The bones that follow in a pack, behind the nodes of these. */
#define NEXT_BONES(bones)                                                                          \
    reinterpret_cast<BoneData *>(reinterpret_cast<char *>((bones) + 1) +                           \
                                 (bones)->info.nodeCount * sizeof(BoneNode))

/* Brings a node of a file in the other byte order into ours, adds its name to the table, turns the
 * offsets of its links into pointers and goes on with the nodes behind them. */
static void BoneRelocateNodeTree(BoneData *bones, BoneNode *node) {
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
    NameRegistryRegisterWithId(s_nodeNames, node->name, node->id);

    if (node->child.offset != 0) {
        node->child.node = reinterpret_cast<BoneNode *>(node->child.offset +
                                                        reinterpret_cast<std::uintptr_t>(bones));
        BoneRelocateNodeTree(bones, node->child.node);
    }
    if (node->sibling.offset != 0) {
        node->sibling.node = reinterpret_cast<BoneNode *>(node->sibling.offset +
                                                          reinterpret_cast<std::uintptr_t>(bones));
        BoneRelocateNodeTree(bones, node->sibling.node);
    }
}

/* Takes the names of a node and of the nodes behind its links back from the table. */
static void BoneUnregisterNodeTree(BoneData *bones, BoneNode *node) {
    NameRegistryRelease(s_nodeNames, node->name, node->id);
    if (node->child.node != 0) {
        BoneUnregisterNodeTree(bones, node->child.node);
    }
    if (node->sibling.node != 0) {
        BoneUnregisterNodeTree(bones, node->sibling.node);
    }
}

int BoneExtractBaseName(char *name, const char *path) {
    const char *separator = "/";
    char *position;
    char *base;
    char buffer[256];

    base = const_cast<char *>(path);
    position = base;
    while ((position = strstr(position, separator)) != 0) {
        position += std::strlen(separator);
        base = position;
    }
    std::strcpy(buffer, base);

    base = strstr(buffer, ".");
    if (base != 0) {
        *base = 0;
    }
    base = strstr(buffer, "_");
    if (base != 0) {
        *base = 0;
    }

    base = buffer;
    if (std::strlen(base) < 32) {
        std::strcpy(name, base);
        return 1;
    }
    return 0;
}

/* Brings the header of the bones into our byte order. Returns 0 for a version below 4. */
static int FixBoneHeader(BoneData *bones) {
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

/* Gives the bones of a pack their ids and puts the pack into the list. Returns 0 when one of them
 * has a version below 4, or when none got an id. */
static int BoneRegisterPack(BonePack *pack) {
    int index;
    BoneData *bones = pack->bones.data;

    pack->id = 0;
    for (index = 0; index < pack->count; index++) {
        if (!FixBoneHeader(bones)) {
            return 0;
        }
        bones->info.id = NameRegistryRegister(s_boneNames, bones->info.name);
        if (bones->info.id != 0) {
            pack->id = bones->info.id;
        }
        BoneRelocateNodeTree(bones, reinterpret_cast<BoneNode *>(bones + 1));
        bones = NEXT_BONES(bones);
    }
    if (pack->id == 0) {
        return 0;
    }

    if (s_bonePacks != 0) {
        BonePack *last = s_bonePacks;

        while (last->next != 0) {
            last = last->next;
        }
        last->next = pack;
    } else {
        s_bonePacks = pack;
    }
    return 1;
}

unsigned int BoneLoadData(BoneData *bones, void (*release)(void *)) {
    BonePack *pack = static_cast<BonePack *>(MotionCalloc(1, sizeof(BonePack)));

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

unsigned int BoneLoadPack(void *file, void (*release)(void *)) {
    BonePack *pack = static_cast<BonePack *>(file);

    if (pack == 0) {
        return 0;
    }

    if (NEEDS_BYTE_SWAP(pack->byteOrderFlag)) {
        MotionSwapBytes32(&pack->count, &pack->count, 1);
        MotionSwapBytes32(&pack->id, &pack->id, 1);
        MotionSwapBytes32(&pack->bones, &pack->bones, 1);
        MotionSwapBytes32(&pack->next, &pack->next, 1);
    }
    pack->bones.data =
        reinterpret_cast<BoneData *>(pack->bones.offset + reinterpret_cast<std::uintptr_t>(pack));
    pack->release = release;

    if (!BoneRegisterPack(pack)) {
        return 0;
    }
    return pack->id;
}

void BoneUnload(unsigned int id) {
    int index;
    BonePack *pack;
    BoneData *bones;
    BonePack *previous;
    void (*release)(void *);

    if (s_bonePacks == 0) {
        return;
    }

    previous = 0;
    pack = s_bonePacks;
    while (pack != 0) {
        if (pack->id == id) {
            if (previous != 0) {
                previous->next = pack->next;
            } else {
                s_bonePacks = pack->next;
            }

            bones = pack->bones.data;
            for (index = 0; index < pack->count; index++) {
                BoneUnregisterNodeTree(bones, reinterpret_cast<BoneNode *>(bones + 1));
                NameRegistryRelease(s_boneNames, bones->info.name, bones->info.id);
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

void BoneInit(int arg0, int arg1, int arg2, int arg3) {
    s_boneNames = NameRegistryCreate();
    s_nodeNames = NameRegistryCreate();
}

void BoneShutdown() {
    if (s_boneNames != 0) {
        NameRegistryDestroy(s_boneNames);
        s_boneNames = 0;
    }
    if (s_nodeNames != 0) {
        NameRegistryDestroy(s_nodeNames);
        s_nodeNames = 0;
    }
}

static BoneData *FindBones(unsigned int id) {
    BonePack *pack;

    if (s_bonePacks == 0) {
        return 0;
    }
    pack = s_bonePacks;
    while (pack != 0) {
        BoneData *bones = pack->bones.data;
        int index;

        for (index = 0; index < pack->count; index++) {
            if (id == bones->info.id) {
                return bones;
            }
            bones = NEXT_BONES(bones);
        }
        pack = pack->next;
    }
    return 0;
}

BoneInfo *BoneFindInfo(unsigned int id) {
    BoneData *bones = FindBones(id);

    if (bones != 0) {
        return &bones->info;
    }
    return 0;
}

unsigned int BoneFindIdByName(const char *name) {
    if (s_boneNames != 0) {
        return NameRegistryFind(s_boneNames, name);
    }
    return 0;
}

unsigned int BoneFindNodeIdByName(const char *name) {
    if (s_nodeNames != 0) {
        return NameRegistryFind(s_nodeNames, name);
    }
    return 0;
}

unsigned int BoneFindIdByPath(const char *path) {
    char name[32];

    if (BoneExtractBaseName(name, path)) {
        return BoneFindIdByName(name);
    }
    return 0;
}
