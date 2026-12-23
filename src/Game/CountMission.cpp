/* Mission::CountMission (class name from RTTI): a mission with two counters that derives virtually
 * from Mission::Mission. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first); the object also emits Mission's two
 * in-class virtual functions, which its vtable uses, before these. */
#include "Game/CountMission.h"

namespace Mission {

CountMission::CountMission(int id, int index, int arg2, int arg3, int arg4, int arg5)
    : Mission(id, index), field_0x8(arg2), field_0xC(arg3), field_0x10(arg4), field_0x14(arg5),
      field_0x28(id, index, arg2) {
    fn_8016AF48();
}

CountMission::~CountMission() {}

int CountMission::fn_8016B240(int which) {
    if (which == 0) {
        return field_0x18;
    }
    return field_0x1C;
}

int CountMission::fn_8016B238() {
    return field_0x8;
}

int CountMission::fn_8016B230() {
    return field_0xC;
}

void CountMission::fn_8016B224(int value, int which) {
    if (which == 0) {
        if (value < 0) {
            field_0x18 += value;
            if (field_0x18 < 0) {
                field_0x18 = 0;
            }
        } else {
            field_0x18 += value;
            field_0x28.fn_802ED4E0(field_0x18);
            if (field_0x18 >= field_0x8) {
                fn_8016B2A4();
            }
        }
    } else if (field_0xC != 0) {
        field_0x1C += value;
        if (field_0x1C >= field_0xC) {
            fn_8016B270();
        }
    }
}

void CountMission::fn_8016B220(int value, int which) {
    if (which == 0) {
        if (value < 0) {
            field_0x18 = 0;
        } else {
            field_0x18 = value;
            field_0x28.fn_802ED4E0(field_0x18);
            if (field_0x18 >= field_0x8) {
                fn_8016B2A4();
            }
        }
    } else if (field_0xC != 0) {
        field_0x1C = value;
        if (field_0x1C >= field_0xC) {
            fn_8016B270();
        }
    }
}

void CountMission::fn_8016B21C(int value, int which) {
    if (which == 0) {
        field_0x8 = value;
    } else {
        field_0xC = value;
    }
}

void CountMission::fn_8016AF40() {
    field_0x20 = field_0x18;
    field_0x24 = field_0x1C;
    field_0x28.fn_802EBDF0();
}

void CountMission::fn_8016AF44() {
    field_0x18 = field_0x20;
    field_0x1C = field_0x24;
    field_0x28.fn_802EBCF0();
}

void CountMission::fn_8016AF48() {
    field_0x18 = field_0x20 = field_0x10;
    field_0x1C = field_0x24 = field_0x14;
    field_0x28.fn_802EB9E0();
}

int CountMission::fn_8016AF38() {
    return MISSION_KIND_COUNT;
}

} // namespace Mission
