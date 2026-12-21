/* UnkManager_80013BC4 (placeholder name; USA .text 0x8004F930..0x8005097C). Manages registered
 * .ADB texture-animation assets and spawns TTextureChange tasks for clumps and worlds. Definitions
 * are in reverse address order because the compiler emits them in reverse definition order.
 *
 * NonMatching: 12/13 non-template functions have identical instructions in all three regions
 * (fn_8004FE88 has a 1-instruction li scheduling diff and a r27/r30 register diff on cur). The
 * vector's insert (USA 0x80050208), reserve (0x80050798) and their helpers are
 * instruction-identical (50/51 functions, 3,920/4,172 code bytes, in the native USA report). The
 * object still differs in layout: it emits the vector's clear (USA 0x80050028) before fn_8005001C
 * rather than after it, and adds weak copies of __vector_obj's destructor and of
 * UnkHandle_80039ED4's destructor that the original does not have. */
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
        fn_80043D0C(&anim->field_0x44, 4);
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
        node->data = anim;
        return node;
    }
    return NULL;
}

/* Matching workaround: calling RemoveNode(manager, node) swaps r30 and r31, so the loop is kept
 * directly here. */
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
    for (std::vector<UnkSeenEntry_80013BC4>::iterator it = manager->m_seen.begin();
         it != manager->m_seen.end(); ++it) {
        if (it->m_object == target) {
            return true;
        }
    }
    UnkSeenEntry_80013BC4 value(target);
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
        UnkTextureAnimData_8004F0A4 *anim = node->data;
        if (strcmp(tex->name, anim->baseName) == 0 && s_pendingDescCount < 31) {
            s_pendingDescs[s_pendingDescCount].material = material;
            s_pendingDescs[s_pendingDescCount].holder = node;
            s_pendingDescCount++;
        }
        node = node->next;
    }
    return material;
}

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
            UnkTextureAnimData_8004F0A4 *anim = node->data;
            if (strcmp(tex->name, anim->baseName) == 0 && s_pendingDescCount < 31) {
                s_pendingDescs[s_pendingDescCount].material = mat;
                s_pendingDescs[s_pendingDescCount].holder = node;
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

extern "C" void fn_8004F99C(UnkManager_80013BC4 *manager, UnkHandle_80039ED4 handle) {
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
