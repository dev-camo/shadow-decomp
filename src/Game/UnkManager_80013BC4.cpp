/* UnkManager_80013BC4 (placeholder name; USA .text 0x8004F930..0x8005097C). Manages registered
 * .ADB texture-animation assets and spawns TTextureChange tasks for clumps and worlds. Definitions
 * are in reverse address order because the compiler emits them in reverse definition order.
 *
 * NonMatching: 12/13 non-template functions have identical instructions in all three regions
 * (fn_8004FE88 has a 1-instruction li scheduling diff and a r27/r30 register diff on cur); the 15
 * missing weak template functions and .rodata error strings are std::vector<void *>::reserve /
 * insert, which are declared-only in the project's partial MSL <vector> header. */
#include "Game/UnkManager_80013BC4.h"
#include "Game/TTextureChange.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/fn_80043C58.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include <cstring>

float lbl_805E39A0 = -1.0f;

static UnkTextureAnimDesc_8004F22C s_pendingDescs[32];
static int s_pendingDescCount;

extern "C" {
RpClump *fn_80456C54(RpClump *clump, RpAtomic *(*callback)(RpAtomic *, void *), void *data);
RpWorld *fn_8046066C(RpWorld *world, RpMaterial *(*callback)(RpMaterial *, void *), void *data);
}

UnkManager_80013BC4::UnkManager_80013BC4() {
    m_first = NULL;
    m_seen.reserve(0x40);
}

UnkManager_80013BC4::~UnkManager_80013BC4() {}

extern "C" void fn_8005001C(void) {
    lbl_805E39A0 = -1.0f;
}

/* Inferred inline helper (name inferred): unlinks and frees a node and its data. Inlining this
 * into fn_8004FF84 matches its linked-list search loop and r29/r30/r31 register allocation. */
static inline bool RemoveNode(UnkManager_80013BC4 *manager, UnkManagerNode_80013BC4 *node) {
    UnkManagerNode_80013BC4 *cur = manager->m_first;
    UnkManagerNode_80013BC4 *prev = NULL;
    while (cur != NULL) {
        if (cur == node) {
            fn_80049B34(cur->data);
            if (prev != NULL) {
                prev->next = cur->next;
            } else {
                manager->m_first = cur->next;
            }
            fn_80049B34(node);
            return true;
        }
        prev = cur;
        cur = cur->next;
    }
    return false;
}

extern "C" void fn_8004FF84(UnkManager_80013BC4 *manager) {
    while (manager->m_first != NULL) {
        RemoveNode(manager, manager->m_first);
    }
    manager->m_seen.clear();
    fn_8005001C();
}

UnkManagerNode_80013BC4 *fn_8004FE88(UnkManager_80013BC4 *manager, void *data) {
    if (data != NULL) {
        UnkTextureAnimData_8004F0A4 *anim = static_cast<UnkTextureAnimData_8004F0A4 *>(data);
        fn_80043D0C(&anim->totalTime, 4);
        fn_80043D0C(reinterpret_cast<u8 *>(anim) + 0x44, 4);
        fn_80043D0C(&anim->frameCount, 4);
        int i = 0;
        UnkTextureAnimFrame_8004F0A4 *frames = anim->frames;
        for (; i < anim->frameCount; i++) {
            fn_80043D0C(&frames[i].time, 4);
            fn_80043D0C(&frames[i].textureIndex, 4);
        }

        UnkManagerNode_80013BC4 *node;
        UnkManagerNode_80013BC4 *cur = manager->m_first;
        if (cur == NULL) {
            manager->m_first = static_cast<UnkManagerNode_80013BC4 *>(
                fn_80049B60(sizeof(UnkManagerNode_80013BC4), 1, 1));
            manager->m_first->next = NULL;
            node = manager->m_first;
        } else {
            while (cur->next != NULL) {
                cur = cur->next;
            }
            node = static_cast<UnkManagerNode_80013BC4 *>(
                fn_80049B60(sizeof(UnkManagerNode_80013BC4), 1, 1));
            cur->next = node;
        }
        node->data = data;
        return node;
    }
    return NULL;
}

bool fn_8004FE00(UnkManager_80013BC4 *manager, UnkManagerNode_80013BC4 *node) {
    UnkManagerNode_80013BC4 *cur = manager->m_first;
    UnkManagerNode_80013BC4 *prev = NULL;
    while (cur != NULL) {
        if (cur == node) {
            fn_80049B34(cur->data);
            if (prev != NULL) {
                prev->next = cur->next;
            } else {
                manager->m_first = cur->next;
            }
            fn_80049B34(node);
            return true;
        }
        prev = cur;
        cur = cur->next;
    }
    return false;
}

extern "C" bool fn_8004FCC8(UnkManager_80013BC4 *manager, void *target) {
    for (std::vector<void *>::iterator it = manager->m_seen.begin(); it != manager->m_seen.end();
         ++it) {
        if (*it == target) {
            return true;
        }
    }
    void *value = target;
    manager->m_seen.push_back(value);
    return false;
}

extern "C" RpMaterial *fn_8004FC34(RpMaterial *material, void *data) {
    RwTexture *tex = material->texture;
    if (tex == NULL) {
        return material;
    }
    UnkManagerNode_80013BC4 *node = static_cast<UnkManagerNode_80013BC4 *>(data);
    while (node != NULL) {
        UnkTextureAnimData_8004F0A4 *anim = static_cast<UnkTextureAnimData_8004F0A4 *>(node->data);
        if (strcmp(tex->name, anim->baseName) == 0 && s_pendingDescCount < 31) {
            s_pendingDescs[s_pendingDescCount].material = material;
            s_pendingDescs[s_pendingDescCount].holder =
                reinterpret_cast<UnkTextureAnimHolder_8004F22C *>(node);
            s_pendingDescCount++;
        }
        node = node->next;
    }
    return material;
}

extern "C" UnkHandle_80039ED4 fn_8004F930(UnkManager_80013BC4 *manager, const char *name,
                                          Task *parent);

extern "C" UnkHandle_80039ED4 fn_8004FB78(UnkManager_80013BC4 *manager, RpWorld *world,
                                          UnkManagerNode_80013BC4 *node, const char *name,
                                          bool checkSeen, Task *parent) {
    s_pendingDescCount = 0;
    if (checkSeen && fn_8004FCC8(manager, world)) {
        return UnkHandle_80039ED4();
    }
    if (node != NULL) {
        fn_8046066C(world, fn_8004FC34, node);
    } else {
        fn_8046066C(world, fn_8004FC34, manager->m_first);
    }
    return fn_8004F930(manager, name, parent);
}

extern "C" RpAtomic *fn_8004FAA4(RpAtomic *atomic, void *data) {
    RpGeometry *geom = atomic->geometry;
    if (geom == NULL) {
        return atomic;
    }
    s32 numMaterials = geom->matList.numMaterials;
    for (int i = 0; i < numMaterials; i++) {
        RpMaterial *mat = geom->matList.materials[i];
        if (mat == NULL) {
            continue;
        }
        RwTexture *tex = mat->texture;
        if (tex == NULL) {
            continue;
        }
        UnkManagerNode_80013BC4 *node = static_cast<UnkManagerNode_80013BC4 *>(data);
        while (node != NULL) {
            UnkTextureAnimData_8004F0A4 *anim =
                static_cast<UnkTextureAnimData_8004F0A4 *>(node->data);
            if (strcmp(tex->name, anim->baseName) == 0 && s_pendingDescCount < 31) {
                s_pendingDescs[s_pendingDescCount].material = mat;
                s_pendingDescs[s_pendingDescCount].holder =
                    reinterpret_cast<UnkTextureAnimHolder_8004F22C *>(node);
                s_pendingDescCount++;
            }
            node = node->next;
        }
    }
    return atomic;
}

extern "C" UnkHandle_80039ED4 fn_8004F9E8(UnkManager_80013BC4 *manager, RpClump *clump,
                                          UnkManagerNode_80013BC4 *node, const char *name,
                                          bool checkSeen, Task *parent) {
    if (checkSeen && fn_8004FCC8(manager, clump)) {
        return UnkHandle_80039ED4();
    }
    s_pendingDescCount = 0;
    if (node != NULL) {
        fn_80456C54(clump, fn_8004FAA4, node);
    } else {
        fn_80456C54(clump, fn_8004FAA4, manager->m_first);
    }
    return fn_8004F930(manager, name, parent);
}

extern "C" void fn_8004F99C(UnkManager_80013BC4 *manager, const UnkHandle_80039ED4 &handle) {
    (void)manager;
    HandleUser *user = fn_80045A98(handle);
    if (user != NULL) {
        dynamic_cast<TTextureChange *>(user)->Finish();
    }
}

extern "C" UnkHandle_80039ED4 fn_8004F930(UnkManager_80013BC4 *manager, const char *name,
                                          Task *parent) {
    (void)manager;
    if (s_pendingDescCount != 0) {
        return TTextureChange::Create(s_pendingDescs, s_pendingDescCount, name, parent);
    }
    UnkHandle_80039ED4 empty;
    return empty;
}
