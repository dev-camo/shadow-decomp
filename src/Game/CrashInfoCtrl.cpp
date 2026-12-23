/* GadgetBuilder::CrashInfoCtrl (file name inferred from the class name in RTTI). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/CrashInfoCtrl.h"
#include "Game/UnkResource_80012700.h"
#include <cstring>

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
