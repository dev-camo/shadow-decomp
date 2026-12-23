/* Mission::RingMission (class name from RTTI): a count mission whose fn_8016AA98, when fn_80178B5C
 * returns non-null for entry 0 of UnkManager_80079808, passes fn_8016F280's value for the entry's
 * word at 0x28 to the virtual fn_8016B220 with 0 (in a CountMission, which 0 selects the counter at
 * 0x18; see Mission.h). File name inferred from the class. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/RingMission.h"
#include "Game/UnkManager_80079808.h"

namespace Mission {

RingMission::RingMission(int id, int index, int arg2, int arg3)
    : Mission(id, index), CountMission(id, index, arg2, 0, arg3, 0) {}

RingMission::~RingMission() {}

void RingMission::fn_8016AA98() {
    UnkEntry_80178B5C *entry = fn_80178B5C(UnkManager_80079808::Instance(), 0);
    if (entry != 0) {
        fn_8016B220(fn_8016F280(&entry->field_0x28), 0);
    }
}

int RingMission::fn_8016AF38() {
    return MISSION_KIND_RING;
}

} // namespace Mission
