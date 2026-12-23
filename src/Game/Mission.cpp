/* Mission::Mission (class name from RTTI): the base of the mission classes. File name inferred from
 * the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Mission.h"
#include "Game/CsdOneShot.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80074470.h"
#include "Game/UnkManager_8006D6A8.h"
#include "Game/UnkSoundManager_80053164.h"
#include <cstdio>
#include <cstring>

namespace Mission {

Mission::Mission(int id, int index)
    : field_0x4(id), m_type(static_cast<UnkMissionType>(index)), field_0xC(0), field_0x10(0),
      field_0x14(0), field_0x15(0), field_0x18(id, index) {}

Mission::~Mission() {}

void Mission::fn_8016B2A4() {
    field_0xC = 1;
    fn_8016B058();
}

void Mission::fn_8016B270() {
    if (field_0xC != 1) {
        field_0xC = 2;
        fn_8016AF4C();
    }
}

int Mission::fn_8016B240(int which) {
    if (which == 0) {
        return field_0xC == 1;
    }
    return field_0xC == 2;
}

int Mission::fn_8016B238() {
    return 1;
}

int Mission::fn_8016B230() {
    return 1;
}

float Mission::fn_8016B228() {
    return 0.0f;
}

void Mission::fn_8016B224(int value, int which) {}

void Mission::fn_8016B220(int value, int which) {}

void Mission::fn_8016B21C(int value, int which) {}

int Mission::fn_8016B214() {
    return 0;
}

void Mission::fn_8016B210() {}

void Mission::fn_8016B1D0(float dt) {
    (void)dt;
    if (field_0xC != 2 && field_0xC != 1) {
        fn_8016AA98();
    }
}

void Mission::fn_8016B170() {
    field_0x10 = field_0xC;
    field_0x15 = field_0x14;
    field_0x18.fn_802EBDF0();
    fn_8016AF40();
}

void Mission::fn_8016B110() {
    field_0xC = field_0x10;
    field_0x14 = field_0x15;
    field_0x18.fn_802EBCF0();
    fn_8016AF44();
}

void Mission::fn_8016B0AC() {
    field_0x10 = 0;
    field_0xC = 0;
    field_0x15 = 0;
    field_0x14 = 0;
    field_0x18.fn_802EB9E0();
    fn_8016AF48();
}

void Mission::fn_8016B058() {
    if (UnkManager_80074470::Instance()->field_0x8 != 9) {
        field_0x18.fn_802EBE68(1);
        UnkManager_80074470::Instance()->fn_80175EEC(6, false);
    }
}

void Mission::fn_8016AF4C() {
    if (UnkManager_80074470::Instance()->field_0x8 == 9) {
        return;
    }

    UnkManager_8006D6A8 *manager = UnkManager_8006D6A8::Instance();
    if (m_type == manager->m_selected) {
        manager->fn_8016DE3C(MISSION_NORMAL);
    }
    field_0x14 = 0;
    field_0x18.fn_802EBE68(2);

    if (manager->field_0x29 == 0) {
        char file[0x40];
        memset(file, 0, sizeof(file));
        /* The index must select one of the six three-character suffixes. */
        const UnkLanguage language = lbl_8057D6A0.field_0x58.language;
        sprintf(file, "CsdFiles/MissionFailed%s", lbl_8051D528[language]);
        if (m_type == MISSION_HERO) {
            fn_8035367C(file, "mf", "Hero");
        } else if (m_type == MISSION_DARK) {
            fn_8035367C(file, "mf", "Dark");
        }
        fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0x1028, 0, 0);
    }

    manager->fn_8016D9D8();
}

void Mission::fn_8016AF48() {}

void Mission::fn_8016AF44() {}

void Mission::fn_8016AF40() {}

int Mission::fn_8016AF38() {
    return MISSION_KIND_BASIC;
}

} // namespace Mission
