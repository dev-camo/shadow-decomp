/* TBlockManage (class name from RTTI): loads a stage's block table, decides each frame which
 * blocks the position is inside, and has fn_8003A840's manager load and free their parts.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/TBlockManage.h"
#include "Game/HandleUser.h"
#include "Game/Singleton.h"
#include "Game/Task.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkManager_80009548.h"
#include "Game/fn_8003A840.h"
#include "Game/fn_80043C58.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <dolphin/types.h>

TBlockManage *lbl_8051CE88[4] = {NULL, NULL, NULL, NULL};

/* The handles of the managers in lbl_8051CE88, by slot. */
UnkHandle_80039ED4 lbl_80571484[4];

const char *TBlockManage::s_name = "TBlockManage";

void fn_8003AE90(void) {
    memset(lbl_80571484, 0, sizeof(lbl_80571484));
}

TBlockManage::TBlockManage(Task *parent, int slot, const char *path, const Fn8040Vector3 *position)
    : Task(parent), field_0x40(0) {
    m_name = s_name;
    fn_80045A64(*this);
    m_data = NULL;
    m_slot = slot;
    m_position = position;
    fn_8003AC4C(path);
    lbl_80571484[slot] = *fn_80039ED4();
    lbl_8051CE88[slot] = this;
    memset(field_0x2E8, 0, sizeof(field_0x2E8));
    field_0x38 = 0;
}

TBlockManage::~TBlockManage() {
    fn_8003AB08();
    fn_800459CC(*this);
    lbl_8051CE88[m_slot] = NULL;
}

void TBlockManage::fn_8003ACA8(const Fn8040Vector3 *position) {
    m_position = position;
}

bool TBlockManage::fn_8003AC4C(const char *path) {
    fn_8003AB08();
    if (path != NULL) {
        return fn_8003AB68(static_cast<UnkBlockFile_8003AB68 *>(fn_800371D8()->Load(path, NULL)));
    }
    return true;
}

bool TBlockManage::fn_8003AB68(UnkBlockFile_8003AB68 *data) {
    if (data == NULL) {
        return false;
    }
    m_data = data;
    fn_80043D0C(&m_data->m_count, sizeof(m_data->m_count));
    int i;
    UnkBlockRecord_8003AB68 *record = m_data->m_records;
    for (i = 0; i < m_data->m_count; i++) {
        fn_80043D0C(&record->m_block, sizeof(record->m_block));
        fn_80043D0C(&record->m_min, sizeof(record->m_min));
        fn_80043D0C(&record->m_max, sizeof(record->m_max));
        fn_80043D0C(&record->field_0x1C, sizeof(record->field_0x1C));
        record++;
    }
    if (m_data->m_count >= BLOCK_MAX) {
        m_data->m_count = BLOCK_MAX;
    }
    /* Any size from 0x40 to 0x48 gives the original frame; 0x40 is assumed. sprintf does not
     * check it: the name must leave room for itself twice plus 12 characters (unchecked). */
    char path[0x40];
    sprintf(path, "%s/%s_texCM.one", m_data->m_name, m_data->m_name);
    fn_8003A840()->LoadBlockTextures(path, NULL);
    return true;
}

void TBlockManage::fn_8003AB08() {
    if (m_data != NULL) {
        fn_80049B34(m_data);
        m_data = NULL;
    }
    fn_8003A840()->FreeAll();
    memset(&m_current, 0, offsetof(TBlockManage, field_0x978) - offsetof(TBlockManage, m_current));
    field_0x979 = 0;
}

void TBlockManage::Update(float) {
    fn_8003A8AC();
    fn_8003A6B4();
    if (field_0x40 != 0) {
        field_0x40--;
    }
}

void TBlockManage::fn_8003AAB0(int block, int request) {
    field_0x2E8[block] = request;
}

bool TBlockManage::fn_8003AA30(int block, int mode) {
    switch (mode) {
    case 0:
        for (int row = 0; row < 2; row++) {
            if (field_0x48[row][block] != 0) {
                return true;
            }
        }
        break;
    case 1:
        if (field_0x48[m_current][block] != 0) {
            return true;
        }
        break;
    }
    return false;
}

void TBlockManage::fn_8003A8AC() {
    if (m_data != NULL) {
        s16 inside[BLOCK_MAX];
        memset(inside, 0, sizeof(inside));
        int i;
        UnkBlockRecord_8003AB68 *records = m_data->m_records;
        int current = m_current;
        for (i = 0; i < m_data->m_count; i++) {
            UnkBlockRecord_8003AB68 &record = records[i];
            int block = record.m_block;
            switch (field_0x2E8[block]) {
            case 1:
                inside[block] = 1;
                break;
            case 2:
                inside[block] = 0;
                break;
            default:
                if (fn_8003A550(&record.m_min, &record.m_max, m_position)) {
                    inside[block] = 1;
                }
                break;
            }
        }
        bool changed = field_0x38;
        field_0x38 = 0;
        for (int i = 0; i < BLOCK_MAX; i++) {
            if (field_0x48[current][i] != inside[i]) {
                changed = true;
                break;
            }
        }
        if (changed) {
            int next = m_current + 1;
            if (next >= 2) {
                next = 0;
            }
            memcpy(field_0x48[next], inside, sizeof(inside));
            m_current = next;
        }
        memset(field_0x2E8, 0, sizeof(field_0x2E8));
    }
}

UnkManager_8003A840 *fn_8003A840(void) {
    if (lbl_805EDFBC == NULL) {
        lbl_805EDFBC = Sonicteam::System::CreateStatic<UnkManager_8003A840>::Create();
    }
    return lbl_805EDFBC;
}

/* Requests the parts of the blocks the position is inside in either row and frees the loaded
 * parts of the others; field_0x828 lists the loaded blocks (ended by -1), field_0x978 says a
 * current block is still loading and field_0x979 that all current blocks are loaded. Not
 * matching (row loop only, 4 instructions): the original sets the found flag in r0 on each exit
 * of the row loop (1 on a hit, 0 after both rows) and then tests it, as an expanded inline call
 * returning a bool would; this source clears `needed` before the loop instead. No second copy
 * of such a helper exists in any region, so none is assumed. */
void TBlockManage::fn_8003A6B4() {
    s16 i;
    bool any = false;
    int count = 0;
    field_0x978 = 0;
    for (i = 0; i < BLOCK_MAX; i++) {
        bool needed = false;
        for (int row = 0; row < 2; row++) {
            if (field_0x48[row][i] != 0) {
                needed = true;
                break;
            }
        }
        if (needed) {
            if (field_0x588[i] == NULL) {
                field_0x588[i] = fn_8003A840()->CreatePart(m_data, i);
            } else if (field_0x588[i]->m_state == 5) {
                field_0x828[count++] = i;
            }
        } else if (field_0x588[i] != NULL && field_0x588[i]->m_state == 5) {
            fn_8003A840()->FreePart(field_0x588[i]);
            field_0x588[i] = NULL;
        }
        if (field_0x48[m_current][i] != 0) {
            any = true;
            if (field_0x588[i] != NULL && field_0x588[i]->m_state != 5) {
                field_0x978 = 1;
            }
        }
    }
    field_0x828[count] = -1;
    if (any && field_0x978 == 0) {
        field_0x979 = 1;
    }
}

bool TBlockManage::fn_8003A550(const Fn8040Vector3 *min, const Fn8040Vector3 *max,
                               const Fn8040Vector3 *position) {
    if (position == NULL) {
        const Fn8040Vector3 *player = fn_80010244(UnkManager_80009548::Instance(), 0);
        if (player->x < min->x) {
            return false;
        }
        if (player->x >= max->x) {
            return false;
        }
        if (player->y < min->y) {
            return false;
        }
        if (player->y >= max->y) {
            return false;
        }
        if (player->z < min->z) {
            return false;
        }
        if (player->z >= max->z) {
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

UnkBlockPart_8003A540 *TBlockManage::fn_8003A540(int block) {
    return field_0x588[block];
}

void TBlockManage::fn_8003A52C() {
    field_0x38 = 1;
    field_0x979 = 0;
}

bool TBlockManage::fn_8003A4FC(int block) {
    UnkBlockPart_8003A540 *part = field_0x588[block];
    if (part != NULL && part->m_state == 5) {
        return true;
    }
    return false;
}

bool TBlockManage::fn_8003A4C0(int block) {
    UnkBlockPart_8003A540 *part = field_0x588[block];
    if (part != NULL) {
        switch (part->m_state) {
        case 1:
        case 2:
        case 3:
        case 4:
            return true;
        }
    }
    return false;
}

/* Allocates (fn_80049B90) the list of the distinct blocks whose bounds contain the position and
 * returns how many there are; with none, *blocks is NULL and it returns 0. The caller frees the
 * list (fn_80049B34). Not matching: the same instructions, but the non-volatile registers of
 * count, records, data, i and block are numbered differently and the prologue loads m_data
 * before the memset arguments instead of after them. */
s32 TBlockManage::fn_8003A380(s16 **blocks, const Fn8040Vector3 *position) {
    UnkBlockRecord_8003AB68 *records = m_data->m_records;
    s16 count = 0;
    u8 inside[BLOCK_MAX];
    memset(inside, 0, sizeof(inside));
    UnkBlockFile_8003AB68 *data = m_data;
    for (s16 i = 0; i < data->m_count; i++) {
        UnkBlockRecord_8003AB68 &record = records[i];
        int block = record.m_block;
        if (fn_8003A550(&record.m_min, &record.m_max, position) && !inside[block]) {
            inside[block] = 1;
            count++;
        }
    }
    if (count != 0) {
        *blocks = static_cast<s16 *>(fn_80049B90(count * sizeof(s16), 2));
    } else {
        *blocks = NULL;
        return 0;
    }
    s16 n = 0;
    for (s16 i = 0; i < BLOCK_MAX; i++) {
        if (inside[i]) {
            (*blocks)[n++] = i;
            if (n == count) {
                return count;
            }
        }
    }
    return count;
}

/* Returns the blocks the position is inside (all stages' slot 0 manager), or an empty pointer
 * when there is no manager or no block. Unchecked: m_blocks holds 24 ids, but fn_8003A380 can
 * return up to BLOCK_MAX, and memcpy copies all of them. When no block is found the new
 * forBlockCheck is not deleted (it leaks). */
boost::shared_ptr<TBlockManage::forBlockCheck> fn_8003A154(const Fn8040Vector3 *position) {
    TBlockManage *manager = lbl_8051CE88[0];
    boost::shared_ptr<TBlockManage::forBlockCheck> empty;
    if (manager == NULL) {
        return empty;
    }
    TBlockManage::forBlockCheck *check = new TBlockManage::forBlockCheck;
    s16 *blocks;
    check->m_count = manager->fn_8003A380(&blocks, position);
    if (blocks == NULL) {
        return empty;
    }
    memcpy(check->m_blocks, blocks, check->m_count * sizeof(s16));
    fn_80049B34(blocks);
    return boost::shared_ptr<TBlockManage::forBlockCheck>(check);
}

bool fn_80039EDC(boost::weak_ptr<TBlockManage::forBlockCheck> list) {
    TBlockManage *const manager = lbl_8051CE88[0];
    if (manager == NULL) {
        return false;
    }
    boost::shared_ptr<TBlockManage::forBlockCheck> check = list.lock();
    if (check.get() != NULL) {
        for (int i = 0; i < check->m_count; i++) {
            if (manager->fn_8003A4C0(check->m_blocks[i])) {
                return true;
            }
        }
    }
    return false;
}
