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
    RegistInfo(0, MISSION_KIND_GOAL, 0);
    RegistInfo(1, MISSION_KIND_ENEMY, ENEMY_GROUP_GUN);
    RegistInfo(2, MISSION_KIND_ENEMY, ENEMY_GROUP_BK);
    RegistInfo(3, MISSION_KIND_COUNT, 0);
    RegistInfo(4, MISSION_KIND_COUNT, 0);
    RegistInfo(5, MISSION_KIND_ENEMY, ENEMY_GROUP_BK);
    RegistInfo(6, MISSION_KIND_COUNT, 0);
    RegistInfo(7, MISSION_KIND_COUNT, 0);
    RegistInfo(8, MISSION_KIND_COUNT, 0);
    RegistInfo(9, MISSION_KIND_ENEMY, ENEMY_GROUP_GUN);
    RegistInfo(10, MISSION_KIND_COUNT, 0);
    RegistInfo(11, MISSION_KIND_ENEMY, ENEMY_GROUP_GUN);
    RegistInfo(12, MISSION_KIND_RING, 0);
    RegistInfo(13, MISSION_KIND_TIMER_COUNT, 0);
    RegistInfo(14, MISSION_KIND_TIMER_COUNT, 0);
    RegistInfo(15, MISSION_KIND_ENEMY, ENEMY_GROUP_GUN);
    RegistInfo(16, MISSION_KIND_COUNT, 0);
    RegistInfo(17, MISSION_KIND_COUNT, 0);
    RegistInfo(18, MISSION_KIND_COUNT, 0);
    RegistInfo(19, MISSION_KIND_COUNT, 0);
    RegistInfo(20, MISSION_KIND_COUNT, 0);
    RegistInfo(21, MISSION_KIND_ENEMY, ENEMY_GROUP_BK);
    RegistInfo(22, MISSION_KIND_COUNT, 0);
    RegistInfo(23, MISSION_KIND_COUNT, 0);
    RegistInfo(24, MISSION_KIND_ENEMY, ENEMY_GROUP_BK);
    RegistInfo(25, MISSION_KIND_ENEMY, ENEMY_GROUP_GUN);
    RegistInfo(26, MISSION_KIND_COUNT, 0);
    RegistInfo(27, MISSION_KIND_COUNT, 0);
    RegistInfo(28, MISSION_KIND_TIMER_GOAL, 0);
    RegistInfo(29, MISSION_KIND_ENEMY, ENEMY_GROUP_BK);
    RegistInfo(30, MISSION_KIND_COUNT, 0);
    RegistInfo(31, MISSION_KIND_ENEMY, ENEMY_GROUP_GUN);
    RegistInfo(32, MISSION_KIND_COUNT, 0);
    RegistInfo(33, MISSION_KIND_TIMER_GOAL, 0);
    RegistInfo(34, MISSION_KIND_TIMER, 0);
    RegistInfo(35, MISSION_KIND_COUNT, 0);
    RegistInfo(36, MISSION_KIND_TIMER_GOAL, 0);
    RegistInfo(37, MISSION_KIND_COUNT, 0);
    RegistInfo(38, MISSION_KIND_COUNT, 0);
    RegistInfo(39, MISSION_KIND_COUNT, 0);
    RegistInfo(40, MISSION_KIND_TIMER, 0);
}

MissionFactory::~MissionFactory() {}

void MissionFactory::RegistInfo(int id, int kind, int arg2) {
    /* Not read afterwards: the original constructs it (pair's default constructor, USA (GUPE8P)
     * 0x8016C634) and assigns the insert's result to it (pair's operator=, 0x8016C594). Only an
     * assertion of the Xbox release reads it (0x22F56E). */
    std::pair<std::map<int, UnkRecord_8016C508>::iterator, bool> result;
    result =
        field_0x0.insert(std::pair<int, UnkRecord_8016C508>(id, UnkRecord_8016C508(kind, arg2)));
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
        switch (record->m_kind) {
        case MISSION_KIND_BASIC:
            mission = boost::shared_ptr<Mission::Mission>(new Mission::Mission(id, index));
            break;
        case MISSION_KIND_GOAL:
            mission = boost::shared_ptr<Mission::Mission>(new Mission::GoalMission(id, index));
            break;
        case MISSION_KIND_COUNT:
            mission = boost::shared_ptr<Mission::Mission>(
                new Mission::CountMission(id, index, record->field_0x8, record->field_0xC, 0, 0));
            break;
        case MISSION_KIND_ENEMY:
            // The PS2 release (SLUS-21261) stores a word in the record at 0x4292D8 but
            // reads its low byte for the group at 0x428488.
            mission = boost::shared_ptr<Mission::Mission>(new Mission::EnemyMission(
                id, index, static_cast<EnemyGroup>(record->field_0x4), record->field_0x8, 0));
            break;
        case MISSION_KIND_TIMER:
            mission = boost::shared_ptr<Mission::Mission>(
                new Mission::TimerMission(id, index, record->field_0x8));
            break;
        case MISSION_KIND_TIMER_GOAL:
            mission = boost::shared_ptr<Mission::Mission>(
                new Mission::TimerGoalMission(id, index, record->field_0x8));
            break;
        case MISSION_KIND_TIMER_COUNT:
            mission = boost::shared_ptr<Mission::Mission>(
                new Mission::TimerCountMission(id, index, record->field_0x8, record->field_0xC));
            break;
        case MISSION_KIND_RING:
            mission = boost::shared_ptr<Mission::Mission>(
                new Mission::RingMission(id, index, record->field_0x8, 0));
            break;
        }
    }

    return mission;
}
