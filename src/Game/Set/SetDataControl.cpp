/* The set objects of a stage: SetDataControl loads setid.bin and the stage's set files
 * (stg%04d/stg%04d_*.dat) and owns their records (SetAdapterRecord) and the gadget adapters
 * (SetAdapter), one for each record. The file name is inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Set/SetDataControl.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/System/Memory.h"
#include "Game/System/FileManager.h"
#include "Game/Set/SetAdapter.h"
#include "Game/Set/SetControl.h"
#include "Game/System/Endian.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include <cstdint>
#include <cstring>

inline void SetDataControl::ResetAdapters() {
    for (int i = 0; i < ADAPTER_COUNT; i++) {
        m_adapters[i].Reset();
        m_adapters[i].m_record = &m_records[i];
    }
    memset(m_records, 0, ADAPTER_COUNT * sizeof(SetAdapterRecord));
}

SetAdapter::SetAdapter()
    : m_record(0), m_prev(0), m_next(0), m_task(0), m_typeIndex(-1), m_adapterState(0) {}

SetAdapterRecord::SetAdapterRecord() {
    position.x = 0.0f;
    position.y = 0.0f;
    position.z = 0.0f;
    rotation.x = 0.0f;
    rotation.y = 0.0f;
    rotation.z = 0.0f;
    flags = 0;
    initialFlags = 0;
    kind = 0;
    comId = 0;
    range = 0;
    parameterSize = 0;
    parameters = 0;
}

SetDataControl::SetDataControl() {
    m_types = 0;
    m_recordCount = 0;
    m_parameterSize = 0;
    m_skippedCount = 0;
    m_adapters = new SetAdapter[ADAPTER_COUNT];
    m_records = new SetAdapterRecord[ADAPTER_COUNT];
    m_parameters = static_cast<u32 *>(AllocateMemory(PARAMETER_BUFFER_SIZE, HEAP_ETC));
    m_flags.Clear();
    for (int i = 0; i < LIST_COUNT; i++) {
        m_lists[i] = 0;
    }
    ResetAdapters();
}

SetAdapter::~SetAdapter() {}

SetDataControl::~SetDataControl() {
    if (m_parameters) {
        FreeMemory(m_parameters);
        m_parameters = 0;
    }
    if (m_records) {
        delete[] m_records;
        m_records = 0;
    }
    if (m_adapters) {
        delete[] m_adapters;
        m_adapters = 0;
    }
    m_types = 0;
    m_recordCount = 0;
    m_parameterSize = 0;
}

bool SetDataControl::Load(const char *path) {
    SetFileHeader *file = static_cast<SetFileHeader *>(FileManager::Instance()->Load(path, 0));
    if (file) {
        SwapSetFileHeader(file);
        if (strncmp(file->magic, g_setFileMagic, 4) != 0) {
            FreeMemory(file);
            return false;
        }

        int first = m_recordCount;
        int parameterWord = m_parameterSize;
        if (file->recordCount != 0) {
            memcpy(&m_records[first], reinterpret_cast<SetAdapterRecord *>(file + 1),
                   file->recordCount * sizeof(SetAdapterRecord));
            m_recordCount += file->recordCount;
            static const char *s_recordFormat = "ffffffiisccii";
            SwapRecords(&m_records[first], s_recordFormat, file->recordCount);
            int count = file->recordCount;
            for (int i = 0; i < count; i++) {
                m_records[first + i].flags = m_records[first + i].initialFlags;
            }
        }
        if (file->parameterSize != 0) {
            parameterWord /= 4;
            /* The parameter words follow the last record. Their address is a sum of integers: the
             * PS2 release (SLUS-21261) adds the size of the header first (0x2DA2C4), and its
             * compiler adds it last when the sum is one of pointers. */
            std::uintptr_t words = reinterpret_cast<std::uintptr_t>(file + 1) +
                                   file->recordCount * sizeof(SetAdapterRecord);
            memcpy(&m_parameters[parameterWord], reinterpret_cast<u32 *>(words),
                   file->parameterSize);
            SwapWords(&m_parameters[parameterWord], file->parameterSize);
            int count = file->recordCount;
            for (int i = 0; i < count; i++) {
                m_records[first + i].parameters = &m_parameters[parameterWord];
                int size = m_records[first + i].parameterSize;
                parameterWord += size / 4;
                m_parameterSize += size;
            }
        }
        FreeMemory(file);
        BuildAdapterLists();
        return true;
    }
    return false;
}

bool SetDataControl::Load(const char *path, u32 setBits, u32 clearBits) {
    int first = m_recordCount;
    if (Load(path)) {
        for (int i = first; i < m_recordCount; i++) {
            m_records[i].flags |= setBits;
            m_records[i].flags &= ~clearBits;
            m_records[i].initialFlags |= setBits;
            m_records[i].initialFlags &= ~clearBits;
        }
        return true;
    }
    return false;
}

bool SetDataControl::LoadBitTable(const char *path) {
    u32 size;
    SetIdHeader *file = static_cast<SetIdHeader *>(FileManager::Instance()->Load(path, &size));
    SwapSetIdHeader(file);
    int bytes = file->count * sizeof(SetIdEntry);
    m_setIdCount = file->count;
    m_setIds = static_cast<SetIdEntry *>(AllocateMemory(bytes, HEAP_ETC));
    memcpy(m_setIds, file + 1, bytes);
#ifndef PLATFORM_PS2
    for (int i = 0; i < m_setIdCount; i++) {
        SwapSetIdEntry(&m_setIds[i]);
    }
#endif
    FreeMemory(file);
    return true;
}

void SetDataControl::Unload() {
    for (int i = 0; i < ADAPTER_COUNT; i++) {
        if (m_records[i].initialFlags & SetAdapter::FLAG_OWNS_PARAMETERS) {
            FreeMemory(m_records[i].parameters);
            m_records[i].parameters = 0;
            m_records[i].parameterSize = 0;
        }
    }
    memset(m_records, 0, ADAPTER_COUNT * sizeof(SetAdapterRecord));
    for (int i = 0; i < ADAPTER_COUNT; i++) {
        m_adapters[i].Reset();
    }
    m_recordCount = 0;
    m_parameterSize = 0;
    ResetAdapters();
}

void SetDataControl::UnloadBitTable() {
    if (m_setIds) {
        FreeMemory(m_setIds);
        m_setIds = 0;
    }
    m_setIdCount = 0;
}

void SetDataControl::BuildAdapterLists() {
    for (int id = 0; id < LIST_COUNT; id++) {
        BuildAdapterList(id);
    }
}

inline void SetDataControl::AddAdapter(int id, SetAdapter *adapter) {
    if (!m_lists[id]) {
        m_lists[id] = adapter;
        adapter->m_prev = adapter;
        adapter->m_next = 0;
    } else {
        SetAdapter *last = m_lists[id]->m_prev;
        last->m_next = adapter;
        adapter->m_prev = last;
        adapter->m_next = 0;
        m_lists[id]->m_prev = adapter;
    }
}

void SetDataControl::BuildAdapterList(int id) {
    m_lists[id] = 0;
    for (int i = 0; i < ADAPTER_COUNT; i++) {
        SetAdapter *adapter = &m_adapters[i];
        if (adapter->m_record->IsActive() && id == adapter->m_record->comId) {
            AddAdapter(id, adapter);
        }
    }
}

void SetDataControl::RemoveAdapter(int id, SetAdapter *adapter) {
    if (adapter && adapter->m_prev) {
        if (m_lists[id] == adapter) {
            SetAdapter *last = m_lists[id]->m_prev;
            m_lists[id] = adapter->m_next;
            if (m_lists[id]) {
                m_lists[id]->m_prev = last;
            }
        } else {
            adapter->m_prev->m_next = adapter->m_next;
            if (adapter->m_next) {
                adapter->m_next->m_prev = adapter->m_prev;
            }
        }
        adapter->m_prev = 0;
        adapter->m_next = 0;
    }
}

void SetDataControl::Update(const Vector3 *position) {
    if (m_types == 0) {
        return;
    }
    SetAdapter *adapter = m_adapters;
    SetAdapterRecord *record;
    m_skippedCount = 0;
    for (int i = 0; i < ADAPTER_COUNT; i++, adapter++) {
        record = adapter->m_record;
        if (m_flags.Test(FLAG_SUSPENDED) && record && !(record->flags & SetAdapter::FLAG_DS1_SET)) {
            continue;
        }
        if (record && (record->flags & SetAdapter::FLAG_HAS_TASK)) {
            m_skippedCount++;
            continue;
        }
        if (!record->IsActive()) {
            if (!(record->initialFlags & SetAdapter::FLAG_ACTIVE)) {
                continue;
            }
            if (record->flags & SetAdapter::FLAG_REACTIVATE) {
                u32 kept = record->flags & (SetAdapter::FLAG_KEEP_STATE | SetAdapter::FLAG_SAVED);
                if (kept != 0) {
                    record->flags = record->initialFlags;
                    record->flags |= kept | SetAdapter::FLAG_ACTIVE;
                    record->flags &= ~SetAdapter::FLAG_REACTIVATE;
                } else {
                    record->flags = record->initialFlags;
                    record->flags |= SetAdapter::FLAG_ACTIVE;
                    record->flags &= ~SetAdapter::FLAG_REACTIVATE;
                }
                BuildAdapterList(record->comId);
            } else if (record->flags & SetAdapter::FLAG_WAKE_UP) {
                record->flags = record->initialFlags;
                record->flags |= SetAdapter::FLAG_ACTIVE;
                record->flags &= ~(SetAdapter::FLAG_REACTIVATE | SetAdapter::FLAG_ASLEEP);
                BuildAdapterList(record->comId);
            } else if (record->flags & SetAdapter::FLAG_REACTIVATE_OUT_OF_RANGE) {
                if (!IsInRange(adapter, position)) {
                    record->flags |= SetAdapter::FLAG_REACTIVATE;
                }
            }
        } else if (adapter->m_typeIndex >= 0) {
            CreateInRange(adapter, position);
        }
    }
}

void SetDataControl::Update(const Vector3 *position0, const Vector3 *position1) {
    if (m_types == 0) {
        return;
    }
    SetAdapter *adapter = m_adapters;
    SetAdapterRecord *record;
    m_skippedCount = 0;
    for (int i = 0; i < ADAPTER_COUNT; i++, adapter++) {
        record = adapter->m_record;
        if (m_flags.Test(FLAG_SUSPENDED) && record && !(record->flags & SetAdapter::FLAG_DS1_SET)) {
            continue;
        }
        if (record && (record->flags & SetAdapter::FLAG_HAS_TASK)) {
            m_skippedCount++;
            continue;
        }
        if (!record->IsActive()) {
            if (!(record->initialFlags & SetAdapter::FLAG_ACTIVE)) {
                continue;
            }
            if (record->flags & SetAdapter::FLAG_REACTIVATE) {
                u32 kept = record->flags & (SetAdapter::FLAG_KEEP_STATE | SetAdapter::FLAG_SAVED);
                if (kept != 0) {
                    record->flags = record->initialFlags;
                    record->flags |= kept | SetAdapter::FLAG_ACTIVE;
                    record->flags &= ~SetAdapter::FLAG_REACTIVATE;
                } else {
                    record->flags = record->initialFlags;
                    record->flags |= SetAdapter::FLAG_ACTIVE;
                    record->flags &= ~SetAdapter::FLAG_REACTIVATE;
                }
                BuildAdapterList(record->comId);
            } else if (record->flags & SetAdapter::FLAG_WAKE_UP) {
                record->flags = record->initialFlags;
                record->flags |= SetAdapter::FLAG_ACTIVE;
                record->flags &= ~(SetAdapter::FLAG_REACTIVATE | SetAdapter::FLAG_ASLEEP);
                BuildAdapterList(record->comId);
            } else if (record->flags & SetAdapter::FLAG_REACTIVATE_OUT_OF_RANGE) {
                if (!IsInRange(adapter, position0) && !IsInRange(adapter, position1)) {
                    record->flags |= SetAdapter::FLAG_REACTIVATE;
                }
            }
        } else if (adapter->m_typeIndex >= 0) {
            if (!CreateInRange(adapter, position0)) {
                CreateInRange(adapter, position1);
            }
        }
    }
}

bool SetDataControl::IsInRange(SetAdapter *adapter, const Vector3 *position) {
    SetAdapterRecord *record = adapter->m_record;
    if (record->flags & (SetAdapter::FLAG_ALWAYS_IN_RANGE | SetAdapter::FLAG_IN_RANGE_ONCE)) {
        return true;
    }
    Vector3 offset(record->position.x, record->position.y, record->position.z);
    offset -= *position;
    float range = 10000.0f * (record->range * record->range);
    return offset.LengthSquared() <= range;
}

bool SetDataControl::CreateInRange(SetAdapter *adapter, const Vector3 *position) {
    SetAdapterRecord *record = adapter->m_record;
    if ((record->flags & SetAdapter::FLAG_HAS_TASK) || (record->flags & SetAdapter::FLAG_ASLEEP)) {
        return false;
    }
    if (IsInRange(adapter, position)) {
        record->flags &= ~(SetAdapter::FLAG_REACTIVATE | SetAdapter::FLAG_IN_RANGE_ONCE);
        m_types[adapter->m_typeIndex]->create(adapter);
        return true;
    }
    return false;
}

/* Returns the first type in types whose id is kind, or null. Matching workaround: an inferred
 * inline function (name inferred). In SelectGadgetTypes, where the entry is found, a conditional
 * branch only jumps over an unconditional one (USA (GUPE8P) 0x800CA4A4, 0x800CA4A8): this compiler
 * does that for a return in an expanded function, while a break gives a single conditional branch.
 * And the entry is tested for null once more behind the loop (0x800CA4C0; 0x2D97D8 in the PS2
 * release, SLUS-21261, and 0x259736 in the North American Xbox release). With the search written
 * out in SelectGadgetTypes none of seven forms has the original's 58 words: the entry marked in the
 * loop, which a break then leaves, with or without a variable for the id (55); a pointer that
 * starts as null and is set in the loop (59); the entry tested behind the loop, after a break,
 * after a while loop with both conditions, with a pointer that walks the list, or with the entry in
 * a variable (56 each). Revisit when a release with a copy turns up. */
static inline GadgetTypeInfo *FindType(GadgetTypeInfo **types, u32 kind) {
    for (int i = 0; types[i]; i++) {
        if (kind == types[i]->id) {
            return types[i];
        }
    }
    return 0;
}

/* Returns the index in types of the type whose id is kind, or -1. Matching workaround: an inferred
 * inline function (name inferred). SetUpSetAdapter has the same two branches (0x800CA308,
 * 0x800CA30C), and the index and the -1 go into one store (0x800CA328; PS2 0x2D95E8, Xbox
 * 0x2597B2). With the search written out there none of six forms has the original's 27 words: a
 * variable that starts as -1 and is set in the loop, with or without a variable for the id, or the
 * member used in the same way (29 each); the -1 chosen behind the loop, by a conditional expression
 * (31), by an if (30) or after a while loop with both conditions (30). Revisit when a release with
 * a copy turns up. */
static inline int FindTypeIndex(GadgetTypeInfo **types, u16 kind) {
    for (int i = 0; types[i]; i++) {
        if (kind == types[i]->id) {
            return i;
        }
    }
    return -1;
}

bool SetDataControl::SelectGadgetTypes(GadgetTypeInfo **types, int stage) {
    if (!m_setIds) {
        return false;
    }
    for (int i = 0; types[i]; i++) {
        types[i]->flags &= ~GadgetTypeInfo::FLAG_SELECTED;
    }
    for (int i = 0; i < m_setIdCount; i++) {
        u32 mask = m_setIds[i].stageMask[stage / 32];
        if (mask & (1 << (31 - stage % 32))) {
            GadgetTypeInfo *type = FindType(types, m_setIds[i].kind);
            if (type) {
                type->flags |= GadgetTypeInfo::FLAG_SELECTED;
            }
        }
    }
    return true;
}

void SetDataControl::InitializeGadgetTypes(GadgetTypeInfo **types) {
    int count = 0;
    for (; types[count]; count++) {
        if ((types[count]->flags & GadgetTypeInfo::FLAG_SELECTED) && types[count]->initialize) {
            types[count]->initialize();
        }
    }
    m_typeCount = count;
}

void SetDataControl::FinalizeGadgetTypes(GadgetTypeInfo **types) {
    for (int i = 0; types[i]; i++) {
        if ((types[i]->flags & GadgetTypeInfo::FLAG_SELECTED) && types[i]->finalize) {
            types[i]->finalize();
        }
    }
}

void SetDataControl::SetUpSetAdapter() {
    for (int i = 0; i < ADAPTER_COUNT; i++) {
        SetAdapter *adapter = &m_adapters[i];
        if (adapter->m_record) {
            adapter->m_typeIndex = FindTypeIndex(m_types, adapter->m_record->kind);
        }
    }
}

SetAdapter *SetDataControl::GetAdapters(int id) {
    if (0 <= id && id < LIST_COUNT) {
        return m_lists[id];
    }
    return 0;
}

void SetDataControl::FinishForRestart() {
    for (int i = 0; i < ADAPTER_COUNT; i++) {
        m_records[i].flags |= SetAdapter::FLAG_FINISH;
    }
    TaskManager::Instance()->ResetSetObjects();
}

void SetDataControl::Restart() {
    for (int i = 0; i < ADAPTER_COUNT; i++) {
        m_records[i].flags = m_records[i].initialFlags;
    }
    for (int i = 0; i < ADAPTER_COUNT; i++) {
        m_adapters[i].DeleteState();
    }
    BuildAdapterLists();
}

void SetDataControl::FinishForContinue() {
    for (int i = 0; i < ADAPTER_COUNT; i++) {
        m_records[i].flags |= SetAdapter::FLAG_FINISH;
    }
    TaskManager::Instance()->ResetSetObjects();
}

void SetDataControl::Continue() {
    for (int i = 0; i < ADAPTER_COUNT; i++) {
        if (!(m_records[i].initialFlags & SetAdapter::FLAG_SAVED) &&
            !(m_records[i].flags & SetAdapter::FLAG_SAVED)) {
            if (m_records[i].initialFlags & SetAdapter::FLAG_INACTIVE_ON_CONTINUE) {
                m_records[i].flags = m_records[i].initialFlags;
                m_records[i].flags &= ~SetAdapter::FLAG_ACTIVE;
            } else if (m_records[i].flags & SetAdapter::FLAG_KEEP_STATE_ON_CONTINUE) {
                m_records[i].flags = m_records[i].initialFlags;
                m_records[i].flags |= SetAdapter::FLAG_KEEP_STATE_ON_CONTINUE;
            } else {
                m_records[i].flags = m_records[i].initialFlags;
                m_adapters[i].DeleteState();
            }
        }
    }
    BuildAdapterLists();
}

void SetDataControl::Save() {
    for (int i = 0; i < ADAPTER_COUNT; i++) {
        if (m_records[i].flags & SetAdapter::FLAG_KEEP_STATE) {
            m_records[i].flags |= SetAdapter::FLAG_SAVED;
        }
    }
}

void SetDataControl::Suspend() {
    m_flags.Set(FLAG_SUSPENDED);
}

void SetDataControl::Resume() {
    m_flags.Reset(FLAG_SUSPENDED);
}

void SetDataControl::ForEachAdapter(SetAdapterCallback callback, SetAdapterEventArgs *args) {
    if (args->m_comId >= 0) {
        u8 id = args->m_comId;
        for (int i = 0; i < ADAPTER_COUNT; i++) {
            SetAdapter *adapter = &m_adapters[i];
            if ((adapter->m_record->initialFlags & SetAdapter::FLAG_ACTIVE) &&
                id == adapter->m_record->comId) {
                if (!callback(adapter, args)) {
                    return;
                }
            }
        }
    } else {
        for (int i = 0; i < ADAPTER_COUNT; i++) {
            SetAdapter *adapter = &m_adapters[i];
            if (adapter->m_record->initialFlags & SetAdapter::FLAG_ACTIVE) {
                if (!callback(adapter, args)) {
                    return;
                }
            }
        }
    }
}
