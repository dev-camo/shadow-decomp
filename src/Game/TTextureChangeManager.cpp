/* TTextureChangeManager (USA (GUPE8P) .text 0x8004F930..0x8005097C) manages registered .ADB
 * texture-animation assets and spawns TTextureChange tasks for clumps and worlds. The file is named
 * after its class. Definitions are in reverse address order because the compiler emits them in
 * reverse definition order. */
#include "Game/TTextureChangeManager.h"
#include "Game/TTextureChange.h"
#include "Game/AllocateMemory.h"
#include "Game/ByteOrder.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include <cstring>

float g_textureChangeTime = -1.0f;

static UnkTextureAnimDesc_8004F22C s_pendingDescs[32];
static int s_pendingDescCount;

TTextureChangeManager::TTextureChangeManager() {
    m_first = NULL;
    m_seen.reserve(0x40);
}

TTextureChangeManager::~TTextureChangeManager() {}

void TTextureChangeManager::ReleaseAll() {
    while (m_first != NULL) {
        ReleaseAdsFile(m_first);
    }
    m_seen.clear();
    ResetTextureChangeTime();
}

UnkManagerNode_80013BC4 *TTextureChangeManager::EntryAdsFile(void *data) {
    UnkManagerNode_80013BC4 *cur;
    UnkTextureAnimData_8004F0A4 *anim;
    int i;
    UnkTextureAnimFrame_8004F0A4 *frames;
    UnkManagerNode_80013BC4 *node;

    anim = static_cast<UnkTextureAnimData_8004F0A4 *>(data);
    if (anim != NULL) {
        SwapWords(&anim->totalTime, 4);
        SwapWords(&anim->startTimer, 4);
        SwapWords(&anim->numOfItem, 4);
        frames = reinterpret_cast<UnkTextureAnimFrame_8004F0A4 *>(anim + 1);
        for (i = 0; i < anim->numOfItem; i++) {
            SwapWords(&frames[i].time, 4);
            SwapWords(&frames[i].textureIndex, 4);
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

bool TTextureChangeManager::ReleaseAdsFile(UnkManagerNode_80013BC4 *node) {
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

bool TTextureChangeManager::MarkSeen(void *target) {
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

/* Collects material once for each node whose animation changes its texture (name inferred from
 * addStock). */
static RpMaterial *AddMaterialStocks(RpMaterial *material, void *data) {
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

Handle TTextureChangeManager::CreateTextureChangeForWorld(RpWorld *world,
                                                          UnkManagerNode_80013BC4 *node,
                                                          const char *name, bool checkSeen,
                                                          Task *parent) {
    s_pendingDescCount = 0;
    if (checkSeen && MarkSeen(world)) {
        return Handle();
    }
    if (node != NULL) {
        RpWorldForAllMaterials(world, AddMaterialStocks, node);
    } else {
        RpWorldForAllMaterials(world, AddMaterialStocks, m_first);
    }
    return CreateTextureChange(name, parent);
}

/* The same for the materials of an atomic. */
static RpAtomic *AddAtomicStocks(RpAtomic *atomic, void *data) {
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

Handle TTextureChangeManager::CreateTextureChangeForClump(RpClump *clump,
                                                          UnkManagerNode_80013BC4 *node,
                                                          const char *name, bool checkSeen,
                                                          Task *parent) {
    if (checkSeen && MarkSeen(clump)) {
        return Handle();
    }
    s_pendingDescCount = 0;
    if (node != NULL) {
        RpClumpForAllAtomics(clump, AddAtomicStocks, node);
    } else {
        RpClumpForAllAtomics(clump, AddAtomicStocks, m_first);
    }
    return CreateTextureChange(name, parent);
}

void TTextureChangeManager::FinishTextureChange(Handle handle) {
    HandleUser *user = FindHandleUser(handle);
    if (user != NULL) {
        dynamic_cast<TTextureChange *>(user)->Finish();
    }
}

Handle TTextureChangeManager::CreateTextureChange(const char *name, Task *parent) {
    if (s_pendingDescCount != 0) {
        return TTextureChange::Create(s_pendingDescs, s_pendingDescCount, name, parent);
    }
    Handle empty;
    return empty;
}
