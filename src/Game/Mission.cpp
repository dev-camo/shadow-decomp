/* Mission::Mission (class name from RTTI): the base of the mission classes; with it the mission
 * table (UnkTable_8016C764) and the factory that creates a mission from a table entry (fn_8016B384).
 * File name inferred from the class. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/Mission.h"
#include "Game/CountMission.h"
#include "Game/CsdOneShot.h"
#include "Game/DebugMissionClearCollision.h"
#include "Game/EnemyMission.h"
#include "Game/GoalMission.h"
#include "Game/RingMission.h"
#include "Game/TimerCountMission.h"
#include "Game/TimerGoalMission.h"
#include "Game/TimerMission.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80074470.h"
#include "Game/UnkManager_8006D6A8.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkTable_8016C764.h"
#include <cstdio>
#include <cstring>

UnkTable_8016C764::UnkTable_8016C764() {
    field_0x0.clear();
    fn_8016C508(0, 1, 0);
    fn_8016C508(1, 3, 0);
    fn_8016C508(2, 3, 2);
    fn_8016C508(3, 2, 0);
    fn_8016C508(4, 2, 0);
    fn_8016C508(5, 3, 2);
    fn_8016C508(6, 2, 0);
    fn_8016C508(7, 2, 0);
    fn_8016C508(8, 2, 0);
    fn_8016C508(9, 3, 0);
    fn_8016C508(10, 2, 0);
    fn_8016C508(11, 3, 0);
    fn_8016C508(12, 7, 0);
    fn_8016C508(13, 6, 0);
    fn_8016C508(14, 6, 0);
    fn_8016C508(15, 3, 0);
    fn_8016C508(16, 2, 0);
    fn_8016C508(17, 2, 0);
    fn_8016C508(18, 2, 0);
    fn_8016C508(19, 2, 0);
    fn_8016C508(20, 2, 0);
    fn_8016C508(21, 3, 2);
    fn_8016C508(22, 2, 0);
    fn_8016C508(23, 2, 0);
    fn_8016C508(24, 3, 2);
    fn_8016C508(25, 3, 0);
    fn_8016C508(26, 2, 0);
    fn_8016C508(27, 2, 0);
    fn_8016C508(28, 5, 0);
    fn_8016C508(29, 3, 2);
    fn_8016C508(30, 2, 0);
    fn_8016C508(31, 3, 0);
    fn_8016C508(32, 2, 0);
    fn_8016C508(33, 5, 0);
    fn_8016C508(34, 4, 0);
    fn_8016C508(35, 2, 0);
    fn_8016C508(36, 5, 0);
    fn_8016C508(37, 2, 0);
    fn_8016C508(38, 2, 0);
    fn_8016C508(39, 2, 0);
    fn_8016C508(40, 4, 0);
}

UnkTable_8016C764::~UnkTable_8016C764() {}

void UnkTable_8016C764::fn_8016C508(int id, int arg1, int arg2) {
    /* Not read afterwards: the original constructs it (pair's default constructor, USA 0x8016C634)
     * and assigns the insert's result to it (pair's operator=, USA 0x8016C594). */
    std::pair<std::map<int, UnkRecord_8016C508>::iterator, bool> result;
    result =
        field_0x0.insert(std::pair<int, UnkRecord_8016C508>(id, UnkRecord_8016C508(arg1, arg2)));
}

const UnkRecord_8016C508 *UnkTable_8016C764::fn_8016C3D8(int id) const {
    std::map<int, UnkRecord_8016C508>::const_iterator it = field_0x0.find(id);
    if (it == field_0x0.end()) {
        return 0;
    }
    return &it->second;
}

void UnkTable_8016C764::fn_8016C2AC(int id, const UnkRecord_8016C508 &record) {
    std::map<int, UnkRecord_8016C508>::iterator it = field_0x0.find(id);
    if (it != field_0x0.end()) {
        it->second = record;
    }
}

boost::shared_ptr<Mission::Mission> fn_8016B384(const UnkTable_8016C764 *table, int id, int index) {
    boost::shared_ptr<Mission::Mission> mission;
    const UnkRecord_8016C508 *record = table->fn_8016C3D8(id);

    if (record != 0) {
        switch (record->field_0x0) {
        case 0:
            mission = boost::shared_ptr<Mission::Mission>(new Mission::Mission(id, index));
            break;
        case 1:
            mission = boost::shared_ptr<Mission::Mission>(new Mission::GoalMission(id, index));
            break;
        case 2:
            mission = boost::shared_ptr<Mission::Mission>(
                new Mission::CountMission(id, index, record->field_0x8, record->field_0xC, 0, 0));
            break;
        case 3:
            mission = boost::shared_ptr<Mission::Mission>(
                new Mission::EnemyMission(id, index, record->field_0x4, record->field_0x8, 0));
            break;
        case 4:
            mission = boost::shared_ptr<Mission::Mission>(
                new Mission::TimerMission(id, index, record->field_0x8));
            break;
        case 5:
            mission = boost::shared_ptr<Mission::Mission>(
                new Mission::TimerGoalMission(id, index, record->field_0x8));
            break;
        case 6:
            mission = boost::shared_ptr<Mission::Mission>(
                new Mission::TimerCountMission(id, index, record->field_0x8, record->field_0xC));
            break;
        case 7:
            mission = boost::shared_ptr<Mission::Mission>(
                new Mission::RingMission(id, index, record->field_0x8, 0));
            break;
        }
    }

    return mission;
}

namespace Mission {

Mission::Mission(int id, int index)
    : field_0x4(id), field_0x8(index), field_0xC(0), field_0x10(0), field_0x14(0), field_0x15(0),
      field_0x18(id, index) {}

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

/* Matching workaround: disable dead assignment elimination only for the lookup's caller.
 * Even with a language local, the default puts the address of lbl_8057D6A0 in r4 instead of
 * r5 at USA (GUPE8P) 0x8016AF4C, changing eight of 67 words. A shared inline lookup gives the
 * same difference. Applying the setting file-wide changes 18 other retained functions.
 * Revisit with the original language accessor or compiler settings. */
#pragma opt_dead_assignments off
void Mission::fn_8016AF4C() {
    if (UnkManager_80074470::Instance()->field_0x8 == 9) {
        return;
    }

    UnkManager_8006D6A8 *manager = UnkManager_8006D6A8::Instance();
    if (field_0x8 == manager->field_0x20) {
        manager->fn_8016DE3C(1);
    }
    field_0x14 = 0;
    field_0x18.fn_802EBE68(2);

    if (manager->field_0x29 == 0) {
        char file[0x40];
        memset(file, 0, sizeof(file));
        /* The index must select one of the six three-character suffixes. */
        const s32 language = lbl_8057D6A0.field_0x58.field_0x0;
        sprintf(file, "CsdFiles/MissionFailed%s", lbl_8051D528[language]);
        if (field_0x8 == 2) {
            fn_8035367C(file, "mf", "Hero");
        } else if (field_0x8 == 0) {
            fn_8035367C(file, "mf", "Dark");
        }
        fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0x1028, 0, 0);
    }

    manager->fn_8016D9D8();
}
#pragma opt_dead_assignments reset

void Mission::fn_8016AF48() {}

void Mission::fn_8016AF44() {}

void Mission::fn_8016AF40() {}

int Mission::fn_8016AF38() {
    return 0;
}

} // namespace Mission

/* Matching workaround: enable automatic inlining for the deferred templates. The tree cleanup
 * at USA (GUPE8P) 0x8016D290 expands one recursive level (240 bytes, 104 without it). Enabling
 * it for the whole file expands fn_8016AF4C into fn_8016B270 (288 bytes instead of 52).
 * Revisit when the original MSL settings are known. */
#pragma auto_inline on
