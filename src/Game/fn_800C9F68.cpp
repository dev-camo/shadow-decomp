/* The set object manager: loads a stage's set files (setid.bin and stg%04d/stg%04d_*.dat) and
 * owns the gadget owner records (UnkGadgetOwner_800C9CD0, UnkOwnerManager_800C9B84). File name
 * from its first function; the original name is unknown. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/Gadget.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/SetManagerTask.h"
#include "Game/TGameDefaultParam.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkGadgetOwner_800C9CD0.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80009548.h"
#include "Game/UnkManager_800CB69C.h"
#include "Game/UnkObject_800CB08C.h"
#include "Game/UnkOwnerManager_800C9B84.h"
#include "Game/UnkResource_80012700.h"
#include "Game/WakeupByRangeEventArgs.h"
#include "Game/fn_80043C58.h"
#include "Game/fn_80177CF8.h"
#include "Game/fn_802062FC.h"
#include "Game/fn_80305AD8.h"
#include "Game/fn_8040_vector_types.h"
#include <cstdio>
#include <cstring>

inline void UnkObject_800CB08C::ResetOwners() {
    for (int i = 0; i < OWNER_COUNT; i++) {
        fn_800C99EC(&m_owners[i]);
        m_owners[i].m_record = &m_records[i];
    }
    memset(m_records, 0, OWNER_COUNT * sizeof(UnkOwnerRecord_800C9D24));
}

/* The game state that this file sets up with fn_800CBB10 (see Game/UnkGlobal_8057D6A0.h). */
UnkGlobal_8057D6A0 lbl_8057D6A0;

/* The tag at the start of a set file. */
static const char *const s_setFileMagic = "sky2";

extern "C" {

void fn_800CBBFC(u8 *dst, int value, u32 count) {
    while (count != 0) {
        *dst = value;
        dst++;
        count--;
    }
}

void fn_800CBBD0(UnkRecord_80203A10 *record) {
    record->field_0x4 = 1;
    record->field_0x8 = 0;
    record->field_0x24 = 1.0f;
    record->field_0x10 = 1.0f;
    record->field_0x18 = 1.0f;
    record->field_0x28 = 3;
}

void fn_800CBBA8(UnkDisplayFlags_800CBBA8 *flags) {
    fn_800CBBFC(reinterpret_cast<u8 *>(flags), 0, sizeof(*flags));
}

void fn_800CBB10(UnkGlobal_8057D6A0 *global) {
    global->field_0x8 = 1;
    global->field_0x9 = 1;
    global->field_0xA = 1;
    fn_800CBA58(&global->field_0x38);
    fn_800CBBD0(&global->field_0xC);
    fn_8027DE0C(&global->field_0x60);
    fn_80305AD8(&global->field_0x7C);
    fn_80305B34(&global->field_0x78);
    global->field_0x7F = 1;
    global->field_0x80 = 1;
    global->field_0x81 = 0;
    global->field_0x82 = 0;
    fn_8033709C(&global->field_0x88);
    fn_800CBBA8(&global->field_0x148);
    fn_80206354(&global->field_0xCC);
    fn_80203890(&global->field_0xA8);
}

TGameDefaultParam *fn_800CBAA4(void) {
    if (TGameDefaultParam::s_instance == 0) {
        static TGameDefaultParam param;
        TGameDefaultParam::s_instance = &param;
    }
    return TGameDefaultParam::s_instance;
}

void fn_800CBA58(UnkBuildSettings_800CBA58 *settings) {
    settings->rom = fn_800CBAA4()->field_0x0;
    settings->region = fn_800CBAA4()->field_0x4;
    settings->area = fn_800CBAA4()->field_0x8;
}

} // extern "C"

UnkOwnerManager_800C9B84::UnkOwnerManager_800C9B84() {
    field_0x0 = new UnkObject_800CB08C;
    field_0x4 = 1;
}

UnkOwnerManager_800C9B84::~UnkOwnerManager_800C9B84() {
    if (field_0x0 != 0) {
        delete field_0x0;
        field_0x0 = 0;
    }
    field_0x4 = 0;
}

extern "C" {

void fn_800CB86C(UnkOwnerManager_800C9B84 *manager, int stageNumber, int stageIndex) {
    char commonPath[32];
    char difficultyPath[32];
    char normalPath[32];
    char path[32];

    fn_800C9718();
    fn_800CAC5C(manager->field_0x0, "setid.bin");
    fn_800CA408(manager->field_0x0, lbl_8052B080, stageIndex);
    fn_800CB2D4(commonPath, sizeof(commonPath), stageNumber);
    fn_800CADBC(manager->field_0x0, commonPath);
    if (lbl_8057D6A0.field_0xCC.field_0x59 != 0) {
        fn_800CB274(difficultyPath, sizeof(difficultyPath), stageNumber);
        fn_800CAD04(manager->field_0x0, difficultyPath, 0x4000, 0xB000);
    } else {
        fn_800CB2A4(normalPath, sizeof(normalPath), stageNumber);
        fn_800CAD04(manager->field_0x0, normalPath, 0x2000, 0xD000);
    }
    fn_800CB244(path, sizeof(path), stageNumber);
    fn_800CAD04(manager->field_0x0, path, 0x8000, 0x7000);
    fn_800CA398(manager->field_0x0, lbl_8052B080);
    manager->field_0x0->m_types = lbl_8052B080;
    fn_800CA2CC(manager->field_0x0);
    manager->field_0x4 = 1;
}

void fn_800CB820(UnkOwnerManager_800C9B84 *manager) {
    fn_800CA338(manager->field_0x0, lbl_8052B080);
    fn_800CAB50(manager->field_0x0);
    fn_800CAB08(manager->field_0x0);
    fn_800C96F4();
}

void fn_800CB7E0(UnkOwnerManager_800C9B84 *manager) {
    if (manager->field_0x0 != 0) {
        fn_800CA258(manager->field_0x0);
        manager->field_0x4 = 0;
    }
}

void fn_800CB798(UnkOwnerManager_800C9B84 *manager) {
    if (manager->field_0x0 != 0) {
        fn_800CA1E0(manager->field_0x0);
        manager->field_0x4 = 1;
    }
    fn_801691F4(fn_800CB69C());
}

void fn_800CB758(UnkOwnerManager_800C9B84 *manager) {
    if (manager->field_0x0 != 0) {
        fn_800CA194(manager->field_0x0);
        manager->field_0x4 = 0;
    }
}

} // extern "C"

UnkManager_800CB69C::~UnkManager_800CB69C() {}

extern "C" {

UnkManager_800CB69C *fn_800CB6D0(void) {
    static UnkManager_800CB69C manager;
    return &manager;
}

UnkManager_800CB69C *fn_800CB69C(void) {
    static UnkManager_800CB69C *s_instance;
    if (s_instance == 0) {
        s_instance = fn_800CB6D0();
    }
    return s_instance;
}

void fn_800CB654(UnkOwnerManager_800C9B84 *manager) {
    if (manager->field_0x0 != 0) {
        fn_800CA0CC(manager->field_0x0);
        manager->field_0x4 = 1;
    }
    fn_80169174(fn_800CB69C());
}

void fn_800CB594(UnkOwnerManager_800C9B84 *manager, float dt) {
    if (manager->field_0x4 != 0 && manager->field_0x0 != 0 && fn_80177CF8() &&
        UnkResourceManager_800122D4::Instance()->m_loadingCount == 0) {
        if (lbl_8057D6A0.field_0xA8.field_0xA != 0) {
            Fn8040Vector3 *position0 = fn_80010244(UnkManager_80009548::Instance(), 0);
            Fn8040Vector3 *position1 = fn_80010244(UnkManager_80009548::Instance(), 1);
            fn_800CA644(manager->field_0x0, position0, position1);
        } else {
            Fn8040Vector3 *position = fn_80010244(UnkManager_80009548::Instance(), 0);
            fn_800CA820(manager->field_0x0, position);
        }
    }
}

UnkGadgetOwner_800C9CD0 *fn_800CB560(UnkOwnerManager_800C9B84 *manager, int id) {
    if (manager->field_0x0 != 0) {
        return fn_800CA2A4(manager->field_0x0, id);
    }
    return 0;
}

void fn_800CB534(UnkOwnerManager_800C9B84 *manager, int id, UnkGadgetOwner_800C9CD0 *owner) {
    if (manager->field_0x0 != 0) {
        fn_800CA9C8(manager->field_0x0, id, owner);
    }
}

void fn_800CB508(UnkOwnerManager_800C9B84 *manager) {
    if (manager->field_0x0 != 0) {
        fn_800CA098(manager->field_0x0);
    }
}

void fn_800CB4D8(UnkOwnerManager_800C9B84 *manager) {
    if (manager->field_0x0 != 0) {
        fn_800CA070(manager->field_0x0);
    }
    fn_800C96CC();
}

void fn_800CB4A8(UnkOwnerManager_800C9B84 *manager) {
    if (manager->field_0x0 != 0) {
        fn_800CA048(manager->field_0x0);
    }
    fn_800C96A4();
}

void fn_800CB47C(UnkOwnerManager_800C9B84 *manager, UnkSetAdapterCallback_800CB47C callback,
                 SetAdapterEventArgs *args) {
    if (manager->field_0x0 != 0) {
        fn_800C9F68(manager->field_0x0, callback, args);
    }
}

} // extern "C"

const char *SetManagerTask::s_name = "SetManagerTask";

SetManagerTask::SetManagerTask(Task *parent) : Task(parent) {
    m_name = s_name;
}

SetManagerTask::~SetManagerTask() {}

void SetManagerTask::Update(float dt) {
    fn_800CB594(fn_800C9B84(), dt);
}

extern "C" {

void fn_800CB368(UnkSetFileHeader_800CB368 *header) {
    static const char *s_format = "ccccii";
    fn_80043C58(header, s_format, 1);
}

void fn_800CB340(UnkSetIdHeader_800CB340 *header) {
    fn_80043D0C(&header->count, sizeof(header->count));
}

void fn_800CB304(UnkSetIdEntry_800CB304 *entry) {
    fn_80043D0C(&entry->kind, sizeof(entry->kind));
    fn_80043D0C(entry->stageMask, sizeof(entry->stageMask));
}

void fn_800CB2D4(char *path, int size, int stage) {
    sprintf(path, "stg%04d/stg%04d_cmn.dat", stage, stage);
}

void fn_800CB2A4(char *path, int size, int stage) {
    sprintf(path, "stg%04d/stg%04d_nrm.dat", stage, stage);
}

void fn_800CB274(char *path, int size, int stage) {
    sprintf(path, "stg%04d/stg%04d_hrd.dat", stage, stage);
}

void fn_800CB244(char *path, int size, int stage) {
    sprintf(path, "stg%04d/stg%04d_ds1.dat", stage, stage);
}

} // extern "C"

UnkGadgetOwner_800C9CD0::UnkGadgetOwner_800C9CD0()
    : m_record(0), m_prev(0), m_next(0), m_task(0), field_0x10(-1), m_adapterState(0) {}

UnkOwnerRecord_800C9D24::UnkOwnerRecord_800C9D24() {
    position.x = 0.0f;
    position.y = 0.0f;
    position.z = 0.0f;
    rotation.x = 0.0f;
    rotation.y = 0.0f;
    rotation.z = 0.0f;
    flags = 0;
    field_0x1C = 0;
    kind = 0;
    field_0x22 = 0;
    field_0x23 = 0;
    parameterSize = 0;
    parameters = 0;
}

UnkObject_800CB08C::UnkObject_800CB08C() {
    m_types = 0;
    m_recordCount = 0;
    m_parameterSize = 0;
    m_skippedCount = 0;
    m_owners = new UnkGadgetOwner_800C9CD0[OWNER_COUNT];
    m_records = new UnkOwnerRecord_800C9D24[OWNER_COUNT];
    m_parameters = static_cast<u32 *>(fn_80049B90(PARAMETER_BUFFER_SIZE, 2));
    m_flags.Clear();
    for (int i = 0; i < LIST_COUNT; i++) {
        m_lists[i] = 0;
    }
    ResetOwners();
}

UnkGadgetOwner_800C9CD0::~UnkGadgetOwner_800C9CD0() {}

UnkObject_800CB08C::~UnkObject_800CB08C() {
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

extern "C" {

bool fn_800CADBC(UnkObject_800CB08C *object, const char *path) {
    UnkSetFileHeader_800CB368 *file =
        static_cast<UnkSetFileHeader_800CB368 *>(fn_800371D8()->Load(path, 0));
    if (file != 0) {
        fn_800CB368(file);
        if (strncmp(file->magic, s_setFileMagic, 4) != 0) {
            fn_80049B34(file);
            return false;
        }

        int first = object->m_recordCount;
        int parameterWord = object->m_parameterSize;
        if (file->recordCount != 0) {
            memcpy(&object->m_records[first],
                   reinterpret_cast<UnkOwnerRecord_800C9D24 *>(file + 1),
                   file->recordCount * sizeof(UnkOwnerRecord_800C9D24));
            object->m_recordCount += file->recordCount;
            static const char *s_recordFormat = "ffffffiisccii";
            fn_80043C58(&object->m_records[first], s_recordFormat, file->recordCount);
            int count = file->recordCount;
            for (int i = 0; i < count; i++) {
                object->m_records[first + i].flags = object->m_records[first + i].field_0x1C;
            }
        }
        if (file->parameterSize != 0) {
            parameterWord /= 4;
            /* The parameter words follow the last record. */
            UnkOwnerRecord_800C9D24 *records =
                reinterpret_cast<UnkOwnerRecord_800C9D24 *>(file + 1);
            memcpy(&object->m_parameters[parameterWord], records + file->recordCount,
                   file->parameterSize);
            fn_80043D0C(&object->m_parameters[parameterWord], file->parameterSize);
            int count = file->recordCount;
            for (int i = 0; i < count; i++) {
                object->m_records[first + i].parameters = &object->m_parameters[parameterWord];
                int size = object->m_records[first + i].parameterSize;
                parameterWord += size / 4;
                object->m_parameterSize += size;
            }
        }
        fn_80049B34(file);
        fn_800CAAC4(object);
        return true;
    }
    return false;
}

bool fn_800CAD04(UnkObject_800CB08C *object, const char *path, u32 setBits, u32 clearBits) {
    int first = object->m_recordCount;
    if (fn_800CADBC(object, path)) {
        for (int i = first; i < object->m_recordCount; i++) {
            object->m_records[i].flags |= setBits;
            object->m_records[i].flags &= ~clearBits;
            object->m_records[i].field_0x1C |= setBits;
            object->m_records[i].field_0x1C &= ~clearBits;
        }
        return true;
    }
    return false;
}

bool fn_800CAC5C(UnkObject_800CB08C *object, const char *path) {
    u32 size;
    UnkSetIdHeader_800CB340 *file =
        static_cast<UnkSetIdHeader_800CB340 *>(fn_800371D8()->Load(path, &size));
    fn_800CB340(file);
    s32 count = file->count;
    object->m_setIdCount = count;
    object->m_setIds = static_cast<UnkSetIdEntry_800CB304 *>(
        fn_80049B90(count * sizeof(UnkSetIdEntry_800CB304), 2));
    memcpy(object->m_setIds, file + 1, count * sizeof(UnkSetIdEntry_800CB304));
    for (int i = 0; i < object->m_setIdCount; i++) {
        fn_800CB304(&object->m_setIds[i]);
    }
    fn_80049B34(file);
    return true;
}

void fn_800CAB50(UnkObject_800CB08C *object) {
    for (int i = 0; i < UnkObject_800CB08C::OWNER_COUNT; i++) {
        if (object->m_records[i].field_0x1C & 0x200000) {
            fn_80049B34(object->m_records[i].parameters);
            object->m_records[i].parameters = 0;
            object->m_records[i].parameterSize = 0;
        }
    }
    memset(object->m_records, 0, UnkObject_800CB08C::OWNER_COUNT * sizeof(UnkOwnerRecord_800C9D24));
    for (int i = 0; i < UnkObject_800CB08C::OWNER_COUNT; i++) {
        fn_800C99EC(&object->m_owners[i]);
    }
    object->m_recordCount = 0;
    object->m_parameterSize = 0;
    object->ResetOwners();
}

void fn_800CAB08(UnkObject_800CB08C *object) {
    if (object->m_setIds != 0) {
        fn_80049B34(object->m_setIds);
        object->m_setIds = 0;
    }
    object->m_setIdCount = 0;
}

void fn_800CAAC4(UnkObject_800CB08C *object) {
    for (int id = 0; id < UnkObject_800CB08C::LIST_COUNT; id++) {
        fn_800CAA3C(object, id);
    }
}

void fn_800CAA3C(UnkObject_800CB08C *object, int id) {
    object->m_lists[id] = 0;
    for (int i = 0; i < UnkObject_800CB08C::OWNER_COUNT; i++) {
        UnkGadgetOwner_800C9CD0 *owner = &object->m_owners[i];
        if ((owner->m_record->flags & 1) && id == owner->m_record->field_0x22) {
            if (object->m_lists[id] == 0) {
                object->m_lists[id] = owner;
                owner->m_prev = owner;
                owner->m_next = 0;
            } else {
                UnkGadgetOwner_800C9CD0 *last = object->m_lists[id]->m_prev;
                last->m_next = owner;
                owner->m_prev = last;
                owner->m_next = 0;
                object->m_lists[id]->m_prev = owner;
            }
        }
    }
}

void fn_800CA9C8(UnkObject_800CB08C *object, int id, UnkGadgetOwner_800C9CD0 *owner) {
    if (owner == 0) {
        return;
    }
    if (owner->m_prev == 0) {
        return;
    }
    if (object->m_lists[id] == owner) {
        UnkGadgetOwner_800C9CD0 *last = object->m_lists[id]->m_prev;
        object->m_lists[id] = owner->m_next;
        if (object->m_lists[id] != 0) {
            object->m_lists[id]->m_prev = last;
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

void fn_800CA820(UnkObject_800CB08C *object, const Fn8040Vector3 *position) {
    if (object->m_types == 0) {
        return;
    }
    UnkGadgetOwner_800C9CD0 *owner = object->m_owners;
    UnkOwnerRecord_800C9D24 *record;
    object->m_skippedCount = 0;
    for (int i = 0; i < UnkObject_800CB08C::OWNER_COUNT; i++, owner++) {
        record = owner->m_record;
        if (object->m_flags.Test(0) && record != 0 && !(record->flags & 0x8000)) {
            continue;
        }
        if (record != 0 && (record->flags & 2)) {
            object->m_skippedCount++;
            continue;
        }
        if (!(record->flags & 1)) {
            if (!(record->field_0x1C & 1)) {
                continue;
            }
            if (record->flags & 0x40) {
                u32 kept = record->flags & 0x208;
                if (kept != 0) {
                    record->flags = record->field_0x1C;
                    record->flags |= kept | 1;
                    record->flags &= ~0x40;
                } else {
                    record->flags = record->field_0x1C;
                    record->flags |= 1;
                    record->flags &= ~0x40;
                }
                fn_800CAA3C(object, record->field_0x22);
            } else if (record->flags & 0x800000) {
                record->flags = record->field_0x1C;
                record->flags |= 1;
                record->flags &= ~0x20040;
                fn_800CAA3C(object, record->field_0x22);
            } else if (record->flags & 0x10000) {
                if (!fn_800CA588(object, owner, position)) {
                    record->flags |= 0x40;
                }
            }
        } else if (owner->field_0x10 >= 0) {
            fn_800CA4F0(object, owner, position);
        }
    }
}

void fn_800CA644(UnkObject_800CB08C *object, const Fn8040Vector3 *position0,
                 const Fn8040Vector3 *position1) {
    if (object->m_types == 0) {
        return;
    }
    UnkGadgetOwner_800C9CD0 *owner = object->m_owners;
    UnkOwnerRecord_800C9D24 *record;
    object->m_skippedCount = 0;
    for (int i = 0; i < UnkObject_800CB08C::OWNER_COUNT; i++, owner++) {
        record = owner->m_record;
        if (object->m_flags.Test(0) && record != 0 && !(record->flags & 0x8000)) {
            continue;
        }
        if (record != 0 && (record->flags & 2)) {
            object->m_skippedCount++;
            continue;
        }
        if (!(record->flags & 1)) {
            if (!(record->field_0x1C & 1)) {
                continue;
            }
            if (record->flags & 0x40) {
                u32 kept = record->flags & 0x208;
                if (kept != 0) {
                    record->flags = record->field_0x1C;
                    record->flags |= kept | 1;
                    record->flags &= ~0x40;
                } else {
                    record->flags = record->field_0x1C;
                    record->flags |= 1;
                    record->flags &= ~0x40;
                }
                fn_800CAA3C(object, record->field_0x22);
            } else if (record->flags & 0x800000) {
                record->flags = record->field_0x1C;
                record->flags |= 1;
                record->flags &= ~0x20040;
                fn_800CAA3C(object, record->field_0x22);
            } else if (record->flags & 0x10000) {
                if (!fn_800CA588(object, owner, position0) &&
                    !fn_800CA588(object, owner, position1)) {
                    record->flags |= 0x40;
                }
            }
        } else if (owner->field_0x10 >= 0) {
            if (!fn_800CA4F0(object, owner, position0)) {
                fn_800CA4F0(object, owner, position1);
            }
        }
    }
}

bool fn_800CA588(UnkObject_800CB08C *object, UnkGadgetOwner_800C9CD0 *owner,
                 const Fn8040Vector3 *position) {
    UnkOwnerRecord_800C9D24 *record = owner->m_record;
    if (record->flags & 0x80800) {
        return true;
    }
    Fn8040Vector3 offset(record->position.x, record->position.y, record->position.z);
    fn_8040CE04(&offset, position);
    float range = 10000.0f * (record->field_0x23 * record->field_0x23);
    return fn_8040CF2C(offset) <= range;
}

bool fn_800CA4F0(UnkObject_800CB08C *object, UnkGadgetOwner_800C9CD0 *owner,
                 const Fn8040Vector3 *position) {
    UnkOwnerRecord_800C9D24 *record = owner->m_record;
    if ((record->flags & 2) || (record->flags & 0x20000)) {
        return false;
    }
    if (fn_800CA588(object, owner, position)) {
        record->flags &= ~0x80040;
        object->m_types[owner->field_0x10]->create(owner);
        return true;
    }
    return false;
}

} // extern "C"

/* Returns the first type in types whose id is kind, or null (behaviour from the expanded code). */
static inline GadgetTypeInfo *FindType(GadgetTypeInfo **types, u32 kind) {
    for (int i = 0; types[i] != 0; i++) {
        if (kind == types[i]->id) {
            return types[i];
        }
    }
    return 0;
}

/* Returns the index in types of the type whose id is kind, or -1 (behaviour from the expanded
 * code). */
static inline int FindTypeIndex(GadgetTypeInfo **types, u16 kind) {
    for (int i = 0; types[i] != 0; i++) {
        if (kind == types[i]->id) {
            return i;
        }
    }
    return -1;
}

extern "C" {

bool fn_800CA408(UnkObject_800CB08C *object, GadgetTypeInfo **types, int stage) {
    if (object->m_setIds == 0) {
        return false;
    }
    for (int i = 0; types[i] != 0; i++) {
        types[i]->field_0x1B &= ~1;
    }
    u32 bit = 1 << (31 - stage % 32);
    int word = stage / 32;
    for (int i = 0; i < object->m_setIdCount; i++) {
        if (object->m_setIds[i].stageMask[word] & bit) {
            GadgetTypeInfo *type = FindType(types, object->m_setIds[i].kind);
            if (type != 0) {
                type->field_0x1B |= 1;
            }
        }
    }
    return true;
}

void fn_800CA398(UnkObject_800CB08C *object, GadgetTypeInfo **types) {
    int count = 0;
    for (; types[count] != 0; count++) {
        if ((types[count]->field_0x1B & 1) && types[count]->hookA != 0) {
            types[count]->hookA();
        }
    }
    object->m_typeCount = count;
}

void fn_800CA338(UnkObject_800CB08C *object, GadgetTypeInfo **types) {
    for (int i = 0; types[i] != 0; i++) {
        if ((types[i]->field_0x1B & 1) && types[i]->hookB != 0) {
            types[i]->hookB();
        }
    }
}

void fn_800CA2CC(UnkObject_800CB08C *object) {
    for (int i = 0; i < UnkObject_800CB08C::OWNER_COUNT; i++) {
        UnkGadgetOwner_800C9CD0 *owner = &object->m_owners[i];
        if (owner->m_record != 0) {
            owner->field_0x10 = FindTypeIndex(object->m_types, owner->m_record->kind);
        }
    }
}

UnkGadgetOwner_800C9CD0 *fn_800CA2A4(UnkObject_800CB08C *object, int id) {
    if (id >= 0 && id < UnkObject_800CB08C::LIST_COUNT) {
        return object->m_lists[id];
    }
    return 0;
}

void fn_800CA258(UnkObject_800CB08C *object) {
    for (int i = 0; i < UnkObject_800CB08C::OWNER_COUNT; i++) {
        object->m_records[i].flags |= 4;
    }
    fn_801EB2C4(fn_8001C4F8());
}

void fn_800CA1E0(UnkObject_800CB08C *object) {
    for (int i = 0; i < UnkObject_800CB08C::OWNER_COUNT; i++) {
        object->m_records[i].flags = object->m_records[i].field_0x1C;
    }
    for (int i = 0; i < UnkObject_800CB08C::OWNER_COUNT; i++) {
        fn_800C9894(&object->m_owners[i]);
    }
    fn_800CAAC4(object);
}

void fn_800CA194(UnkObject_800CB08C *object) {
    for (int i = 0; i < UnkObject_800CB08C::OWNER_COUNT; i++) {
        object->m_records[i].flags |= 4;
    }
    fn_801EB2C4(fn_8001C4F8());
}

void fn_800CA0CC(UnkObject_800CB08C *object) {
    for (int i = 0; i < UnkObject_800CB08C::OWNER_COUNT; i++) {
        if (!(object->m_records[i].field_0x1C & 0x200) && !(object->m_records[i].flags & 0x200)) {
            if (object->m_records[i].field_0x1C & 0x400) {
                object->m_records[i].flags = object->m_records[i].field_0x1C;
                object->m_records[i].flags &= ~1;
            } else if (object->m_records[i].flags & 0x2000000) {
                object->m_records[i].flags = object->m_records[i].field_0x1C;
                object->m_records[i].flags |= 0x2000000;
            } else {
                object->m_records[i].flags = object->m_records[i].field_0x1C;
                fn_800C9894(&object->m_owners[i]);
            }
        }
    }
    fn_800CAAC4(object);
}

void fn_800CA098(UnkObject_800CB08C *object) {
    for (int i = 0; i < UnkObject_800CB08C::OWNER_COUNT; i++) {
        if (object->m_records[i].flags & 8) {
            object->m_records[i].flags |= 0x200;
        }
    }
}

void fn_800CA070(UnkObject_800CB08C *object) {
    object->m_flags.Set(0);
}

void fn_800CA048(UnkObject_800CB08C *object) {
    object->m_flags.Reset(0);
}

void fn_800C9F68(UnkObject_800CB08C *object, UnkSetAdapterCallback_800CB47C callback,
                 SetAdapterEventArgs *args) {
    if (args->field_0x0 >= 0) {
        u8 id = args->field_0x0;
        for (int i = 0; i < UnkObject_800CB08C::OWNER_COUNT; i++) {
            UnkGadgetOwner_800C9CD0 *owner = &object->m_owners[i];
            if ((owner->m_record->field_0x1C & 1) && id == owner->m_record->field_0x22) {
                if (callback(owner, args) == 0) {
                    return;
                }
            }
        }
    } else {
        for (int i = 0; i < UnkObject_800CB08C::OWNER_COUNT; i++) {
            UnkGadgetOwner_800C9CD0 *owner = &object->m_owners[i];
            if (owner->m_record->field_0x1C & 1) {
                if (callback(owner, args) == 0) {
                    return;
                }
            }
        }
    }
}

} // extern "C"
