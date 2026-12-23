/* The resource table lookups and the function that creates a crash info object. They are a file of
 * their own: the PS2 release (SLUS-21261) has them at 0x4C0BE0 to 0x4C0F6C and the class's own
 * functions at 0x4D2B50. The file name follows the first function. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/CrashInfoCtrl.h"
#include "Game/UnkResource_80012700.h"
#include "boost/shared_ptr.hpp"
#include <cstring>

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
