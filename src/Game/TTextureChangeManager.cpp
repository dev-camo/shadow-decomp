/* TTextureChangeManager (USA (GUPE8P) .text 0x8004F930..0x8005097C) manages registered .ADB
 * texture-animation assets and spawns TTextureChange tasks for clumps and worlds. The file is named
 * after its class. Definitions are in reverse address order because the compiler emits them in
 * reverse definition order. */
#include "Game/TTextureChangeManager.h"
#include "Game/TTextureChange.h"
#include "Game/AllocateMemory.h"
#include "Game/fn_80043C58.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include <cstring>

float lbl_805E39A0 = -1.0f;

static UnkTextureAnimDesc_8004F22C s_pendingDescs[32];
static int s_pendingDescCount;

TTextureChangeManager::TTextureChangeManager() {
    m_first = NULL;
    m_seen.reserve(0x40);
}

TTextureChangeManager::~TTextureChangeManager() {}

void TTextureChangeManager::fn_8004FF84() {
    while (m_first != NULL) {
        fn_8004FE00(m_first);
    }
    m_seen.clear();
    fn_8005001C();
}

UnkManagerNode_80013BC4 *TTextureChangeManager::EntryAdsFile(void *data) {
    UnkManagerNode_80013BC4 *cur;
    UnkTextureAnimData_8004F0A4 *anim;
    int i;
    UnkTextureAnimFrame_8004F0A4 *frames;
    UnkManagerNode_80013BC4 *node;

    anim = static_cast<UnkTextureAnimData_8004F0A4 *>(data);
    if (anim != NULL) {
        fn_80043D0C(&anim->totalTime, 4);
        fn_80043D0C(&anim->startTimer, 4);
        fn_80043D0C(&anim->numOfItem, 4);
        frames = reinterpret_cast<UnkTextureAnimFrame_8004F0A4 *>(anim + 1);
        for (i = 0; i < anim->numOfItem; i++) {
            fn_80043D0C(&frames[i].time, 4);
            fn_80043D0C(&frames[i].textureIndex, 4);
        }

        cur = m_first;
        if (cur == NULL) {
            m_first = static_cast<UnkManagerNode_80013BC4 *>(
                AllocateClearedMemory(sizeof(UnkManagerNode_80013BC4), 1, HEAP_EVENT));
            m_first->next = NULL;
            node = m_first;
        } else {
            while (cur->next != NULL) {
                cur = cur->next;
            }
            node = static_cast<UnkManagerNode_80013BC4 *>(
                AllocateClearedMemory(sizeof(UnkManagerNode_80013BC4), 1, HEAP_EVENT));
            cur->next = node;
        }
        node->data = anim;
        return node;
    }
    return NULL;
}

bool TTextureChangeManager::fn_8004FE00(UnkManagerNode_80013BC4 *node) {
    UnkManagerNode_80013BC4 *cur = m_first;
    UnkManagerNode_80013BC4 *prev = NULL;
    while (cur != NULL) {
        if (cur == node) {
            FreeMemory(cur->data);
            if (prev != NULL) {
                prev->next = cur->next;
            } else {
                m_first = cur->next;
            }
            FreeMemory(node);
            return true;
        }
        prev = cur;
        cur = cur->next;
    }
    return false;
}

bool TTextureChangeManager::fn_8004FCC8(void *target) {
    for (std::vector<UnkSeenEntry_80013BC4>::iterator it = m_seen.begin(); it != m_seen.end();
         ++it) {
        if (it->m_object == target) {
            return true;
        }
    }
    UnkSeenEntry_80013BC4 value(target);
    m_seen.push_back(value);
    return false;
}

void TTextureChangeManager::addStock(RpMaterial *material, UnkManagerNode_80013BC4 *node) {
    if (s_pendingDescCount < 31) {
        s_pendingDescs[s_pendingDescCount].material = material;
        s_pendingDescs[s_pendingDescCount].holder = node;
        s_pendingDescCount++;
    }
}

extern "C" RpMaterial *fn_8004FC34(RpMaterial *material, void *data) {
    RwTexture *tex = material->texture;
    if (tex == NULL) {
        return material;
    }
    UnkManagerNode_80013BC4 *node = static_cast<UnkManagerNode_80013BC4 *>(data);
    while (node != NULL) {
        UnkTextureAnimData_8004F0A4 *anim = node->data;
        if (strcmp(tex->name, anim->originalTextureName) == 0) {
            TTextureChangeManager::addStock(material, node);
        }
        node = node->next;
    }
    return material;
}

UnkHandle_80039ED4 TTextureChangeManager::fn_8004FB78(RpWorld *world, UnkManagerNode_80013BC4 *node,
                                                      const char *name, bool checkSeen,
                                                      Task *parent) {
    s_pendingDescCount = 0;
    if (checkSeen && fn_8004FCC8(world)) {
        return UnkHandle_80039ED4();
    }
    if (node != NULL) {
        RpWorldForAllMaterials(world, fn_8004FC34, node);
    } else {
        RpWorldForAllMaterials(world, fn_8004FC34, m_first);
    }
    return fn_8004F930(name, parent);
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
            if (strcmp(tex->name, anim->originalTextureName) == 0) {
                TTextureChangeManager::addStock(mat, node);
            }
            node = node->next;
        }
    }
    return atomic;
}

UnkHandle_80039ED4 TTextureChangeManager::fn_8004F9E8(RpClump *clump, UnkManagerNode_80013BC4 *node,
                                                      const char *name, bool checkSeen,
                                                      Task *parent) {
    if (checkSeen && fn_8004FCC8(clump)) {
        return UnkHandle_80039ED4();
    }
    s_pendingDescCount = 0;
    if (node != NULL) {
        RpClumpForAllAtomics(clump, fn_8004FAA4, node);
    } else {
        RpClumpForAllAtomics(clump, fn_8004FAA4, m_first);
    }
    return fn_8004F930(name, parent);
}

void TTextureChangeManager::fn_8004F99C(UnkHandle_80039ED4 handle) {
    HandleUser *user = fn_80045A98(handle);
    if (user != NULL) {
        dynamic_cast<TTextureChange *>(user)->Finish();
    }
}

UnkHandle_80039ED4 TTextureChangeManager::fn_8004F930(const char *name, Task *parent) {
    if (s_pendingDescCount != 0) {
        return TTextureChange::Create(s_pendingDescs, s_pendingDescCount, name, parent);
    }
    UnkHandle_80039ED4 empty;
    return empty;
}
