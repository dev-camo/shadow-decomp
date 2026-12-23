/* MissionFactory (class name from the North American Xbox release; see Game/MissionFactory.h). It
 * is a file of its own behind the mission's base class: in the E3 2005 prototype (G9SJ8P), whose
 * compiler expanded every visible function of a file, two of the base class's methods still call a
 * table lookup that stands between the two parts (0x801B5824, the name of a mission type). File
 * name inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/MissionFactory.h"
#include "Game/CountMission.h"
#include "Game/EnemyMission.h"
#include "Game/GoalMission.h"
#include "Game/RingMission.h"
#include "Game/TimerCountMission.h"
#include "Game/TimerGoalMission.h"
#include "Game/TimerMission.h"

MissionFactory::MissionFactory() {
    field_0x0.clear();
    RegistInfo(0, 1, 0);
    RegistInfo(1, 3, 0);
    RegistInfo(2, 3, 2);
    RegistInfo(3, 2, 0);
    RegistInfo(4, 2, 0);
    RegistInfo(5, 3, 2);
    RegistInfo(6, 2, 0);
    RegistInfo(7, 2, 0);
    RegistInfo(8, 2, 0);
    RegistInfo(9, 3, 0);
    RegistInfo(10, 2, 0);
    RegistInfo(11, 3, 0);
    RegistInfo(12, 7, 0);
    RegistInfo(13, 6, 0);
    RegistInfo(14, 6, 0);
    RegistInfo(15, 3, 0);
    RegistInfo(16, 2, 0);
    RegistInfo(17, 2, 0);
    RegistInfo(18, 2, 0);
    RegistInfo(19, 2, 0);
    RegistInfo(20, 2, 0);
    RegistInfo(21, 3, 2);
    RegistInfo(22, 2, 0);
    RegistInfo(23, 2, 0);
    RegistInfo(24, 3, 2);
    RegistInfo(25, 3, 0);
    RegistInfo(26, 2, 0);
    RegistInfo(27, 2, 0);
    RegistInfo(28, 5, 0);
    RegistInfo(29, 3, 2);
    RegistInfo(30, 2, 0);
    RegistInfo(31, 3, 0);
    RegistInfo(32, 2, 0);
    RegistInfo(33, 5, 0);
    RegistInfo(34, 4, 0);
    RegistInfo(35, 2, 0);
    RegistInfo(36, 5, 0);
    RegistInfo(37, 2, 0);
    RegistInfo(38, 2, 0);
    RegistInfo(39, 2, 0);
    RegistInfo(40, 4, 0);
}

MissionFactory::~MissionFactory() {}

void MissionFactory::RegistInfo(int id, int arg1, int arg2) {
    /* Not read afterwards: the original constructs it (pair's default constructor, USA (GUPE8P)
     * 0x8016C634) and assigns the insert's result to it (pair's operator=, 0x8016C594). Only an
     * assertion of the Xbox release reads it (0x22F56E). */
    std::pair<std::map<int, UnkRecord_8016C508>::iterator, bool> result;
    result =
        field_0x0.insert(std::pair<int, UnkRecord_8016C508>(id, UnkRecord_8016C508(arg1, arg2)));
}

const UnkRecord_8016C508 *MissionFactory::fn_8016C3D8(int id) const {
    std::map<int, UnkRecord_8016C508>::const_iterator it = field_0x0.find(id);
    if (it == field_0x0.end()) {
        return 0;
    }
    return &it->second;
}

void MissionFactory::fn_8016C2AC(int id, const UnkRecord_8016C508 &record) {
    std::map<int, UnkRecord_8016C508>::iterator it = field_0x0.find(id);
    if (it != field_0x0.end()) {
        it->second = record;
    }
}

boost::shared_ptr<Mission::Mission> MissionFactory::fn_8016B384(int id, int index) const {
    boost::shared_ptr<Mission::Mission> mission;
    const UnkRecord_8016C508 *record = fn_8016C3D8(id);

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
