/* GadgetBuilder::CrashInfoCtrl and the resource table lookups next to it (file name inferred from
 * the class name in RTTI). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/CrashInfoCtrl.h"
#include "Game/UnkResource_80012700.h"
#include "boost/shared_ptr.hpp"
#include <cstring>
#include <dolphin/types.h>

namespace GadgetBuilder {

/* Whether resource has a crash record with that id; false when resource is null (behaviour
 * inferred from its body). */
bool fn_80208BB8(UnkResource_80012700 *resource, int id) {
    if (resource != 0) {
        const UnkCrashRecord_802087F4 *records = resource->m_crashRecords;
        for (int i = 0; i < resource->m_crashRecordCount; i++) {
            if (id == records[i].id) {
                return true;
            }
        }
    }
    return false;
}

/* Creates a CrashInfoCtrl for resource and id in a shared pointer. */
boost::shared_ptr<CrashInfoCtrl> fn_80208978(UnkResource_80012700 *resource, int id) {
    boost::shared_ptr<CrashInfoCtrl> ctrl =
        boost::shared_ptr<CrashInfoCtrl>(new CrashInfoCtrl(resource, id));
    return ctrl;
}

} // namespace GadgetBuilder

UnkResourceEntry_80208900 *fn_80208900(UnkResource_80012700 *resource, const char *name) {
    if (resource != 0) {
        for (int i = 0; i < resource->m_entryCount; i++) {
            if (strcmp(resource->m_entries[i].name, name) == 0) {
                return &resource->m_entries[i];
            }
        }
    }
    return 0;
}

UnkResourceRecord_80208848 *fn_80208888(UnkResource_80012700 *resource, const char *name) {
    if (resource != 0) {
        for (int i = 0; i < resource->m_recordCount; i++) {
            if (strcmp(resource->m_records[i].name, name) == 0) {
                return &resource->m_records[i];
            }
        }
    }
    return 0;
}

UnkResourceRecord_80208848 *fn_80208848(UnkResource_80012700 *resource, int id) {
    if (resource != 0) {
        UnkResourceRecord_80208848 *records = resource->m_records;
        for (int i = 0; i < resource->m_recordCount; i++) {
            if (id == records[i].id) {
                return &records[i];
            }
        }
    }
    return 0;
}

namespace GadgetBuilder {

/* Selects the last crash record of resource whose id equals id (none when resource is null or
 * no record has that id). */
CrashInfoCtrl::CrashInfoCtrl(UnkResource_80012700 *resource, int id)
    : field_0x0(resource), field_0x4(0) {
    if (field_0x0 != 0) {
        for (int i = 0; i < field_0x0->m_crashRecordCount; i++) {
            if (id == field_0x0->m_crashRecords[i].id) {
                field_0x4 = &field_0x0->m_crashRecords[i];
            }
        }
    }
}

const char *CrashInfoCtrl::fn_802087D8() const {
    if (field_0x4 != 0) {
        return field_0x4->field_0x8;
    }
    return 0;
}

const char *CrashInfoCtrl::fn_802087BC() const {
    if (field_0x4 != 0) {
        return field_0x4->field_0xC;
    }
    return 0;
}

const char *CrashInfoCtrl::fn_802087A0() const {
    if (field_0x4 != 0) {
        return field_0x4->field_0x10;
    }
    return 0;
}

const char *CrashInfoCtrl::fn_80208784() const {
    if (field_0x4 != 0) {
        return field_0x4->field_0x14;
    }
    return 0;
}

const char *CrashInfoCtrl::fn_80208768() const {
    if (field_0x4 != 0) {
        return field_0x4->recordName;
    }
    return 0;
}

const UnkCrashEntry_802086C0 *CrashInfoCtrl::fn_802086C0() {
    if (field_0x0 == 0) {
        return 0;
    }
    if (field_0x4 != 0 && field_0x4->crashEntryName != 0) {
        for (int i = 0; i < field_0x0->m_crashEntryCount; i++) {
            if (strcmp(field_0x0->m_crashEntries[i].name, field_0x4->crashEntryName) == 0) {
                return &field_0x0->m_crashEntries[i];
            }
        }
    }
    return 0;
}

const UnkResourceRecord_80208848 *CrashInfoCtrl::fn_80208618() {
    if (field_0x0 == 0) {
        return 0;
    }
    if (field_0x4 != 0 && field_0x4->recordName != 0) {
        for (int i = 0; i < field_0x0->m_recordCount; i++) {
            if (strcmp(field_0x0->m_records[i].name, field_0x4->recordName) == 0) {
                return &field_0x0->m_records[i];
            }
        }
    }
    return 0;
}

float CrashInfoCtrl::fn_802085FC() const {
    if (field_0x4 != 0) {
        return field_0x4->field_0x20;
    }
    return 1.0f;
}

} // namespace GadgetBuilder
