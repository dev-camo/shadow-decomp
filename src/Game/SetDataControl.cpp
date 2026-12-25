/* The set objects of a stage: SetDataControl loads setid.bin and the stage's set files
 * (stg%04d/stg%04d_*.dat) and owns their records (SetAdapterRecord) and the gadget owners
 * (SetAdapter), one for each record. The file name is inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/SetDataControl.h"
#include "Game/Gadget.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/SetAdapter.h"
#include "Game/WakeupByRangeEventArgs.h"
#include "Game/fn_80043C58.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/TaskManager.h"
#include <cstring>

inline void SetDataControl::ResetOwners() {
    for (int i = 0; i < OWNER_COUNT; i++) {
        m_owners[i].Reset();
        m_owners[i].m_record = &m_records[i];
    }
    memset(m_records, 0, OWNER_COUNT * sizeof(SetAdapterRecord));
}

SetAdapter::SetAdapter()
    : m_record(0), m_prev(0), m_next(0), m_task(0), m_typeIndex(-1), m_adapterState(0) {}

SetAdapterRecord::SetAdapterRecord() : position(0.0f, 0.0f, 0.0f) {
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
    m_owners = new SetAdapter[OWNER_COUNT];
    m_records = new SetAdapterRecord[OWNER_COUNT];
    m_parameters = static_cast<u32 *>(fn_80049B90(PARAMETER_BUFFER_SIZE, 2));
    m_flags.Clear();
    for (int i = 0; i < LIST_COUNT; i++) {
        m_lists[i] = 0;
    }
    ResetOwners();
}

SetAdapter::~SetAdapter() {}

SetDataControl::~SetDataControl() {
    if (m_parameters != 0) {
        fn_80049B34(m_parameters);
        m_parameters = 0;
    }
    if (m_records != 0) {
        delete[] m_records;
        m_records = 0;
    }
    if (m_owners != 0) {
        delete[] m_owners;
        m_owners = 0;
    }
    m_types = 0;
    m_recordCount = 0;
    m_parameterSize = 0;
}

bool SetDataControl::Load(const char *path) {
    UnkSetFileHeader_800CB368 *file = static_cast<UnkSetFileHeader_800CB368 *>(
        UnkFileManager_800371D8::Instance()->Load(path, 0));
    if (file != 0) {
        fn_800CB368(file);
        if (strncmp(file->magic, g_setFileMagic, 4) != 0) {
            fn_80049B34(file);
            return false;
        }

        int first = m_recordCount;
        int parameterWord = m_parameterSize;
        if (file->recordCount != 0) {
            memcpy(&m_records[first], reinterpret_cast<SetAdapterRecord *>(file + 1),
                   file->recordCount * sizeof(SetAdapterRecord));
            m_recordCount += file->recordCount;
            static const char *s_recordFormat = "ffffffiisccii";
            fn_80043C58(&m_records[first], s_recordFormat, file->recordCount);
            int count = file->recordCount;
            for (int i = 0; i < count; i++) {
                m_records[first + i].flags = m_records[first + i].initialFlags;
            }
        }
        if (file->parameterSize != 0) {
            parameterWord /= 4;
            /* The parameter words follow the last record. */
            SetAdapterRecord *records = reinterpret_cast<SetAdapterRecord *>(file + 1);
            memcpy(&m_parameters[parameterWord], records + file->recordCount, file->parameterSize);
            fn_80043D0C(&m_parameters[parameterWord], file->parameterSize);
            int count = file->recordCount;
            for (int i = 0; i < count; i++) {
                m_records[first + i].parameters = &m_parameters[parameterWord];
                int size = m_records[first + i].parameterSize;
                parameterWord += size / 4;
                m_parameterSize += size;
            }
        }
        fn_80049B34(file);
        fn_800CAAC4();
        return true;
    }
    return false;
}

bool SetDataControl::fn_800CAD04(const char *path, u32 setBits, u32 clearBits) {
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
    UnkSetIdHeader_800CB340 *file = static_cast<UnkSetIdHeader_800CB340 *>(
        UnkFileManager_800371D8::Instance()->Load(path, &size));
    fn_800CB340(file);
    int bytes = file->count * sizeof(UnkSetIdEntry_800CB304);
    m_setIdCount = file->count;
    m_setIds = static_cast<UnkSetIdEntry_800CB304 *>(fn_80049B90(bytes, 2));
    memcpy(m_setIds, file + 1, bytes);
    for (int i = 0; i < m_setIdCount; i++) {
        fn_800CB304(&m_setIds[i]);
    }
    fn_80049B34(file);
    return true;
}

void SetDataControl::fn_800CAB50() {
    for (int i = 0; i < OWNER_COUNT; i++) {
        if (m_records[i].initialFlags & SetAdapter::FLAG_OWNS_PARAMETERS) {
            fn_80049B34(m_records[i].parameters);
            m_records[i].parameters = 0;
            m_records[i].parameterSize = 0;
        }
    }
    memset(m_records, 0, OWNER_COUNT * sizeof(SetAdapterRecord));
    for (int i = 0; i < OWNER_COUNT; i++) {
        m_owners[i].Reset();
    }
    m_recordCount = 0;
    m_parameterSize = 0;
    ResetOwners();
}

void SetDataControl::fn_800CAB08() {
    if (m_setIds != 0) {
        fn_80049B34(m_setIds);
        m_setIds = 0;
    }
    m_setIdCount = 0;
}

void SetDataControl::fn_800CAAC4() {
    for (int id = 0; id < LIST_COUNT; id++) {
        fn_800CAA3C(id);
    }
}

void SetDataControl::fn_800CAA3C(int id) {
    m_lists[id] = 0;
    for (int i = 0; i < OWNER_COUNT; i++) {
        SetAdapter *owner = &m_owners[i];
        if (owner->m_record->IsActive() && id == owner->m_record->comId) {
            if (m_lists[id] == 0) {
                m_lists[id] = owner;
                owner->m_prev = owner;
                owner->m_next = 0;
            } else {
                SetAdapter *last = m_lists[id]->m_prev;
                last->m_next = owner;
                owner->m_prev = last;
                owner->m_next = 0;
                m_lists[id]->m_prev = owner;
            }
        }
    }
}

void SetDataControl::fn_800CA9C8(int id, SetAdapter *owner) {
    if (owner == 0) {
        return;
    }
    if (owner->m_prev == 0) {
        return;
    }
    if (m_lists[id] == owner) {
        SetAdapter *last = m_lists[id]->m_prev;
        m_lists[id] = owner->m_next;
        if (m_lists[id] != 0) {
            m_lists[id]->m_prev = last;
        }
    } else {
        owner->m_prev->m_next = owner->m_next;
        if (owner->m_next != 0) {
            owner->m_next->m_prev = owner->m_prev;
        }
    }
    owner->m_prev = 0;
    owner->m_next = 0;
}

void SetDataControl::fn_800CA820(const Vector3 *position) {
    if (m_types == 0) {
        return;
    }
    SetAdapter *owner = m_owners;
    SetAdapterRecord *record;
    m_skippedCount = 0;
    for (int i = 0; i < OWNER_COUNT; i++, owner++) {
        record = owner->m_record;
        if (m_flags.Test(0) && record != 0 && !(record->flags & SetAdapter::FLAG_DS1_SET)) {
            continue;
        }
        if (record != 0 && (record->flags & SetAdapter::FLAG_HAS_TASK)) {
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
                fn_800CAA3C(record->comId);
            } else if (record->flags & SetAdapter::FLAG_WAKE_UP) {
                record->flags = record->initialFlags;
                record->flags |= SetAdapter::FLAG_ACTIVE;
                record->flags &= ~(SetAdapter::FLAG_REACTIVATE | SetAdapter::FLAG_ASLEEP);
                fn_800CAA3C(record->comId);
            } else if (record->flags & SetAdapter::FLAG_REACTIVATE_OUT_OF_RANGE) {
                if (!fn_800CA588(owner, position)) {
                    record->flags |= SetAdapter::FLAG_REACTIVATE;
                }
            }
        } else if (owner->m_typeIndex >= 0) {
            fn_800CA4F0(owner, position);
        }
    }
}

void SetDataControl::fn_800CA644(const Vector3 *position0, const Vector3 *position1) {
    if (m_types == 0) {
        return;
    }
    SetAdapter *owner = m_owners;
    SetAdapterRecord *record;
    m_skippedCount = 0;
    for (int i = 0; i < OWNER_COUNT; i++, owner++) {
        record = owner->m_record;
        if (m_flags.Test(0) && record != 0 && !(record->flags & SetAdapter::FLAG_DS1_SET)) {
            continue;
        }
        if (record != 0 && (record->flags & SetAdapter::FLAG_HAS_TASK)) {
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
                fn_800CAA3C(record->comId);
            } else if (record->flags & SetAdapter::FLAG_WAKE_UP) {
                record->flags = record->initialFlags;
                record->flags |= SetAdapter::FLAG_ACTIVE;
                record->flags &= ~(SetAdapter::FLAG_REACTIVATE | SetAdapter::FLAG_ASLEEP);
                fn_800CAA3C(record->comId);
            } else if (record->flags & SetAdapter::FLAG_REACTIVATE_OUT_OF_RANGE) {
                if (!fn_800CA588(owner, position0) && !fn_800CA588(owner, position1)) {
                    record->flags |= SetAdapter::FLAG_REACTIVATE;
                }
            }
        } else if (owner->m_typeIndex >= 0) {
            if (!fn_800CA4F0(owner, position0)) {
                fn_800CA4F0(owner, position1);
            }
        }
    }
}

bool SetDataControl::fn_800CA588(SetAdapter *owner, const Vector3 *position) {
    SetAdapterRecord *record = owner->m_record;
    if (record->flags & (SetAdapter::FLAG_ALWAYS_IN_RANGE | SetAdapter::FLAG_IN_RANGE_ONCE)) {
        return true;
    }
    Vector3 offset(record->position.x, record->position.y, record->position.z);
    offset -= *position;
    float range = 10000.0f * (record->range * record->range);
    return offset.LengthSquared() <= range;
}

bool SetDataControl::fn_800CA4F0(SetAdapter *owner, const Vector3 *position) {
    SetAdapterRecord *record = owner->m_record;
    if ((record->flags & SetAdapter::FLAG_HAS_TASK) || (record->flags & SetAdapter::FLAG_ASLEEP)) {
        return false;
    }
    if (fn_800CA588(owner, position)) {
        record->flags &= ~(SetAdapter::FLAG_REACTIVATE | SetAdapter::FLAG_IN_RANGE_ONCE);
        m_types[owner->m_typeIndex]->create(owner);
        return true;
    }
    return false;
}

/* Returns the first type in types whose id is kind, or null. Matching workaround: an inferred
 * inline function (name inferred). In fn_800CA408, where the entry is found, a conditional branch
 * only jumps over an unconditional one (USA (GUPE8P) 0x800CA4A4, 0x800CA4A8): this compiler does
 * that for a return in an expanded function, while a break gives a single conditional branch. And
 * the entry is tested for null once more behind the loop (0x800CA4C0; 0x2D97D8 in the PS2 release,
 * SLUS-21261, and 0x259736 in the North American Xbox release). With the search written out in
 * fn_800CA408 none of seven forms has the original's 58 words: the entry marked in the loop, which
 * a break then leaves, with or without a variable for the id (55); a pointer that starts as null
 * and is set in the loop (59); the entry tested behind the loop, after a break, after a while loop
 * with both conditions, with a pointer that walks the list, or with the entry in a variable (56
 * each). Revisit when a release with a copy turns up. */
static inline GadgetTypeInfo *FindType(GadgetTypeInfo **types, u32 kind) {
    for (int i = 0; types[i] != 0; i++) {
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
    for (int i = 0; types[i] != 0; i++) {
        if (kind == types[i]->id) {
            return i;
        }
    }
    return -1;
}

bool SetDataControl::fn_800CA408(GadgetTypeInfo **types, int stage) {
    if (m_setIds == 0) {
        return false;
    }
    for (int i = 0; types[i] != 0; i++) {
        types[i]->field_0x1B &= ~1;
    }
    for (int i = 0; i < m_setIdCount; i++) {
        u32 mask = m_setIds[i].stageMask[stage / 32];
        if (mask & (1 << (31 - stage % 32))) {
            GadgetTypeInfo *type = FindType(types, m_setIds[i].kind);
            if (type != 0) {
                type->field_0x1B |= 1;
            }
        }
    }
    return true;
}

void SetDataControl::fn_800CA398(GadgetTypeInfo **types) {
    int count = 0;
    for (; types[count] != 0; count++) {
        if ((types[count]->field_0x1B & 1) && types[count]->initialize != 0) {
            types[count]->initialize();
        }
    }
    m_typeCount = count;
}

void SetDataControl::fn_800CA338(GadgetTypeInfo **types) {
    for (int i = 0; types[i] != 0; i++) {
        if ((types[i]->field_0x1B & 1) && types[i]->finalize != 0) {
            types[i]->finalize();
        }
    }
}

void SetDataControl::SetUpSetAdapter() {
    for (int i = 0; i < OWNER_COUNT; i++) {
        SetAdapter *owner = &m_owners[i];
        if (owner->m_record != 0) {
            owner->m_typeIndex = FindTypeIndex(m_types, owner->m_record->kind);
        }
    }
}

SetAdapter *SetDataControl::fn_800CA2A4(int id) {
    if (id >= 0 && id < LIST_COUNT) {
        return m_lists[id];
    }
    return 0;
}

void SetDataControl::fn_800CA258() {
    for (int i = 0; i < OWNER_COUNT; i++) {
        m_records[i].flags |= SetAdapter::FLAG_FINISH;
    }
    TaskManager::Instance()->fn_801EB2C4();
}

void SetDataControl::fn_800CA1E0() {
    for (int i = 0; i < OWNER_COUNT; i++) {
        m_records[i].flags = m_records[i].initialFlags;
    }
    for (int i = 0; i < OWNER_COUNT; i++) {
        m_owners[i].DeleteState();
    }
    fn_800CAAC4();
}

void SetDataControl::fn_800CA194() {
    for (int i = 0; i < OWNER_COUNT; i++) {
        m_records[i].flags |= SetAdapter::FLAG_FINISH;
    }
    TaskManager::Instance()->fn_801EB2C4();
}

void SetDataControl::fn_800CA0CC() {
    for (int i = 0; i < OWNER_COUNT; i++) {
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
                m_owners[i].DeleteState();
            }
        }
    }
    fn_800CAAC4();
}

void SetDataControl::fn_800CA098() {
    for (int i = 0; i < OWNER_COUNT; i++) {
        if (m_records[i].flags & SetAdapter::FLAG_KEEP_STATE) {
            m_records[i].flags |= SetAdapter::FLAG_SAVED;
        }
    }
}

void SetDataControl::fn_800CA070() {
    m_flags.Set(0);
}

void SetDataControl::fn_800CA048() {
    m_flags.Reset(0);
}

void SetDataControl::fn_800C9F68(UnkSetAdapterCallback_800CB47C callback,
                                 SetAdapterEventArgs *args) {
    if (args->field_0x0 >= 0) {
        u8 id = args->field_0x0;
        for (int i = 0; i < OWNER_COUNT; i++) {
            SetAdapter *owner = &m_owners[i];
            if ((owner->m_record->initialFlags & SetAdapter::FLAG_ACTIVE) &&
                id == owner->m_record->comId) {
                if (callback(owner, args) == 0) {
                    return;
                }
            }
        }
    } else {
        for (int i = 0; i < OWNER_COUNT; i++) {
            SetAdapter *owner = &m_owners[i];
            if (owner->m_record->initialFlags & SetAdapter::FLAG_ACTIVE) {
                if (callback(owner, args) == 0) {
                    return;
                }
            }
        }
    }
}
