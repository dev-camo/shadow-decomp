/* TBlockManage: loads and frees the blocks of a stage's land. File name inferred from the class,
 * without its T (see VehicleCar.cpp). Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/System/BlockManage.h"
#include "Game/System/HandleUser.h"
#include "Game/System/Task.h"
#include "Game/System/AllocateMemory.h"
#include "Game/System/FileManager.h"
#include "Game/Camera/CameraManager.h"
#include "Game/System/LandManager.h"
#include "Game/System/ByteOrder.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <dolphin/types.h>

using SonicteamUSA::System::Camera::CameraManager;

Handle TBlockManage::s_handles[4];
TBlockManage *TBlockManage::s_instances[4] = {NULL, NULL, NULL, NULL};

const char *TBlockManage::s_name = "TBlockManage";

void TBlockManage::ClearHandles() {
    memset(s_handles, 0, sizeof(s_handles));
}

TBlockManage::TBlockManage(Task *parent, int slot, const char *path, const Vector3 *position)
    : Task(parent), m_waitFrames(0) {
    m_name = s_name;
    RegisterHandleUser(*this);
    m_file = NULL;
    m_slot = slot;
    m_position = position;
    Load(path);
    s_handles[slot] = *GetHandle();
    s_instances[slot] = this;
    memset(m_requests, 0, sizeof(m_requests));
    m_forceUpdate = false;
}

TBlockManage::~TBlockManage() {
    Unload();
    UnregisterHandleUser(*this);
    s_instances[m_slot] = NULL;
}

void TBlockManage::SetPosition(const Vector3 *position) {
    m_position = position;
}

bool TBlockManage::Load(const char *path) {
    Unload();
    if (path) {
        return SetBlockFile(static_cast<BlockFile *>(FileManager::Instance()->Load(path, NULL)));
    }
    return true;
}

bool TBlockManage::SetBlockFile(BlockFile *file) {
    if (!file) {
        return false;
    }
    m_file = file;
    SwapWords(&m_file->count, sizeof(m_file->count));
    int i;
    BlockRecord *record = m_file->records;
    for (i = 0; i < m_file->count; i++) {
        SwapWords(&record->block, sizeof(record->block));
        SwapWords(&record->min, sizeof(record->min));
        SwapWords(&record->max, sizeof(record->max));
        SwapWords(&record->field_0x1C, sizeof(record->field_0x1C));
        record++;
    }
    if (m_file->count >= BLOCK_MAX) {
        m_file->count = BLOCK_MAX;
    }
    /* Any size from 0x40 to 0x48 gives the original frame; 0x40 is assumed. sprintf does not
     * check it: the name must leave room for itself twice plus 12 characters (unchecked). */
    char path[0x40];
    sprintf(path, "%s/%s_texCM.one", m_file->name, m_file->name);
    LandManager::Instance()->LoadBlockTextures(path, NULL);
    return true;
}

void TBlockManage::Unload() {
    if (m_file != NULL) {
        FreeMemory(m_file);
        m_file = NULL;
    }
    LandManager::Instance()->FreeAll();
    memset(&m_currentRow, 0,
           offsetof(TBlockManage, m_loading) - offsetof(TBlockManage, m_currentRow));
    m_loaded = false;
}

void TBlockManage::Update(float) {
    UpdateInside();
    UpdateParts();
    if (m_waitFrames != 0) {
        m_waitFrames--;
    }
}

void TBlockManage::RequestBlock(int block, Request request) {
    m_requests[block] = request;
}

bool TBlockManage::IsInside(s32 block, InsideQuery query) {
    switch (query) {
    case INSIDE_ANY_ROW:
        for (int row = 0; row < 2; row++) {
            if (m_inside[row][block] != 0) {
                return true;
            }
        }
        break;
    case INSIDE_CURRENT_ROW:
        if (m_inside[m_currentRow][block] != 0) {
            return true;
        }
        break;
    }
    return false;
}

void TBlockManage::UpdateInside() {
    if (m_file != NULL) {
        s16 inside[BLOCK_MAX];
        memset(inside, 0, sizeof(inside));
        int i;
        BlockRecord *records = m_file->records;
        int current = m_currentRow;
        for (i = 0; i < m_file->count; i++) {
            BlockRecord &record = records[i];
            int block = record.block;
            switch (m_requests[block]) {
            case REQUEST_INSIDE:
                inside[block] = 1;
                break;
            case REQUEST_OUTSIDE:
                inside[block] = 0;
                break;
            default:
                if (IsInsideBox(&record.min, &record.max, m_position)) {
                    inside[block] = 1;
                }
                break;
            }
        }
        bool changed = m_forceUpdate;
        m_forceUpdate = false;
        for (int i = 0; i < BLOCK_MAX; i++) {
            if (m_inside[current][i] != inside[i]) {
                changed = true;
                break;
            }
        }
        if (changed) {
            int next = m_currentRow + 1;
            if (next >= 2) {
                next = 0;
            }
            memcpy(m_inside[next], inside, sizeof(inside));
            m_currentRow = next;
        }
        memset(m_requests, 0, sizeof(m_requests));
    }
}

void TBlockManage::UpdateParts() {
    s16 i;
    bool any = false;
    int count = 0;
    m_loading = false;
    for (i = 0; i < BLOCK_MAX; i++) {
        if (IsInside(i, INSIDE_ANY_ROW)) {
            if (!m_parts[i]) {
                m_parts[i] = LandManager::Instance()->CreatePart(m_file, i);
            } else if (m_parts[i]->state == BLOCK_PART_LOADED) {
                m_loadedBlocks[count++] = i;
            }
        } else if (m_parts[i] && m_parts[i]->state == BLOCK_PART_LOADED) {
            LandManager::Instance()->FreePart(m_parts[i]);
            m_parts[i] = NULL;
        }
        if (IsInside(i, INSIDE_CURRENT_ROW) == false) {
            continue;
        }
        any = true;
        if (m_parts[i] && m_parts[i]->state != BLOCK_PART_LOADED) {
            m_loading = true;
        }
    }
    m_loadedBlocks[count] = -1;
    if (any && !m_loading) {
        m_loaded = true;
    }
}

bool TBlockManage::IsInsideBox(const Vector3 *min, const Vector3 *max,
                               const Vector3 *position) const {
    if (!position) {
        const Vector3 &camera = CameraManager::Instance()->GetEye(0);
        if (camera.x < min->x) {
            return false;
        }
        if (camera.x >= max->x) {
            return false;
        }
        if (camera.y < min->y) {
            return false;
        }
        if (camera.y >= max->y) {
            return false;
        }
        if (camera.z < min->z) {
            return false;
        }
        if (camera.z >= max->z) {
            return false;
        }
    } else {
        if (position->x < min->x) {
            return false;
        }
        if (position->x >= max->x) {
            return false;
        }
        if (position->y < min->y) {
            return false;
        }
        if (position->y >= max->y) {
            return false;
        }
        if (position->z < min->z) {
            return false;
        }
        if (position->z >= max->z) {
            return false;
        }
    }
    return true;
}

BlockPart *TBlockManage::GetPart(int block) {
    return m_parts[block];
}

void TBlockManage::ForceUpdate() {
    m_forceUpdate = true;
    m_loaded = false;
}

bool TBlockManage::IsLoaded(int block) {
    BlockPart *part = GetPart(block);
    if (part && part->state == BLOCK_PART_LOADED) {
        return true;
    }
    return false;
}

bool TBlockManage::IsLoading(int block) {
    BlockPart *part = GetPart(block);
    if (part) {
        switch (part->state) {
        case BLOCK_PART_CREATED:
        case BLOCK_PART_LOADING_MODELS:
        case BLOCK_PART_STATE_3:
        case BLOCK_PART_LOADING_COLLISION:
            return true;
        }
    }
    return false;
}

s32 TBlockManage::FindBlocks(s16 **blocks, const Vector3 *position) const {
    s16 i;
    BlockRecord *records = m_file->records;
    s16 count = 0;
    u8 inside[BLOCK_MAX];
    memset(inside, 0, sizeof(inside));
    for (i = 0; i < m_file->count; i++) {
        BlockRecord &record = records[i];
        int block = record.block;
        if (IsInsideBox(&record.min, &record.max, position) && !inside[block]) {
            inside[block] = 1;
            count++;
        }
    }
    if (count) {
        *blocks = static_cast<s16 *>(AllocateMemory(count * sizeof(s16), HEAP_ETC));
    } else {
        *blocks = NULL;
        return 0;
    }
    s16 n = 0;
    for (s16 block = 0; block < BLOCK_MAX; block++) {
        if (inside[block]) {
            (*blocks)[n++] = block;
            if (n == count) {
                return count;
            }
        }
    }
    return count;
}

boost::shared_ptr<TBlockManage::forBlockCheck>
TBlockManage::CreateBlockCheck(const Vector3 *position) {
    TBlockManage *manager = s_instances[0];
    boost::shared_ptr<forBlockCheck> empty;
    if (!manager) {
        return empty;
    }
    forBlockCheck *check = new forBlockCheck;
    s16 *blocks;
    check->m_count = manager->FindBlocks(&blocks, position);
    if (!blocks) {
        //! @bug check is not deleted.
        return empty;
    }
    //! @bug Nothing checks that check has room for all blocks.
    memcpy(check->m_blocks, blocks, check->m_count * sizeof(s16));
    FreeMemory(blocks);
    return boost::shared_ptr<forBlockCheck>(check);
}

bool TBlockManage::IsCheckLoading(boost::weak_ptr<forBlockCheck> check) {
    TBlockManage *const manager = s_instances[0];
    if (!manager) {
        return false;
    }
    boost::shared_ptr<forBlockCheck> blocks = check.lock();
    if (blocks) {
        for (int i = 0; i < blocks->m_count; i++) {
            if (manager->IsLoading(blocks->m_blocks[i])) {
                return true;
            }
        }
    }
    return false;
}
