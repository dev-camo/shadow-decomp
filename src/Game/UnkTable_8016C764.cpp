/* The mission table (UnkTable_8016C764) and the factory that creates a mission from a table entry
 * (fn_8016B384). They are a file of their own behind the mission's base class: in the E3 2005
 * prototype (G9SJ8P), whose compiler expanded every visible function of a file, two of the base
 * class's methods still call a table lookup that stands between the two parts (0x801B5824, the
 * name of a mission type). The file name is a placeholder. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/UnkTable_8016C764.h"
#include "Game/CountMission.h"
#include "Game/EnemyMission.h"
#include "Game/GoalMission.h"
#include "Game/RingMission.h"
#include "Game/TimerCountMission.h"
#include "Game/TimerGoalMission.h"
#include "Game/TimerMission.h"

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
    /* Not read afterwards: the original constructs it (pair's default constructor, USA (GUPE8P)
     * 0x8016C634) and assigns the insert's result to it (pair's operator=, 0x8016C594). Only an
     * assertion of the Xbox release reads it (0x22F56E). */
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
