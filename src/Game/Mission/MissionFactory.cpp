/* MissionFactory (class name from the North American Xbox release; see MissionFactory.h). It
 * is a file of its own behind the mission's base class: in the E3 2005 prototype (G9SJ8P), whose
 * compiler expanded every visible function of a file, two of the base class's methods still call a
 * table lookup that stands between the two parts (0x801B5824, the name of a mission type). File
 * name inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Mission/MissionFactory.h"
#include "Game/Mission/CountMission.h"
#include "Game/Mission/EnemyMission.h"
#include "Game/Mission/GoalMission.h"
#include "Game/Mission/RingMission.h"
#include "Game/Mission/TimerCountMission.h"
#include "Game/Mission/TimerGoalMission.h"
#include "Game/Mission/TimerMission.h"

MissionFactory::MissionFactory() {
    m_infos.clear();
    RegistInfo(0, Mission::Kind::Goal, 0);
    RegistInfo(1, Mission::Kind::Enemy, ENEMY_GROUP_GUN);
    RegistInfo(2, Mission::Kind::Enemy, ENEMY_GROUP_BK);
    RegistInfo(3, Mission::Kind::Count, 0);
    RegistInfo(4, Mission::Kind::Count, 0);
    RegistInfo(5, Mission::Kind::Enemy, ENEMY_GROUP_BK);
    RegistInfo(6, Mission::Kind::Count, 0);
    RegistInfo(7, Mission::Kind::Count, 0);
    RegistInfo(8, Mission::Kind::Count, 0);
    RegistInfo(9, Mission::Kind::Enemy, ENEMY_GROUP_GUN);
    RegistInfo(10, Mission::Kind::Count, 0);
    RegistInfo(11, Mission::Kind::Enemy, ENEMY_GROUP_GUN);
    RegistInfo(12, Mission::Kind::Ring, 0);
    RegistInfo(13, Mission::Kind::TimerCount, 0);
    RegistInfo(14, Mission::Kind::TimerCount, 0);
    RegistInfo(15, Mission::Kind::Enemy, ENEMY_GROUP_GUN);
    RegistInfo(16, Mission::Kind::Count, 0);
    RegistInfo(17, Mission::Kind::Count, 0);
    RegistInfo(18, Mission::Kind::Count, 0);
    RegistInfo(19, Mission::Kind::Count, 0);
    RegistInfo(20, Mission::Kind::Count, 0);
    RegistInfo(21, Mission::Kind::Enemy, ENEMY_GROUP_BK);
    RegistInfo(22, Mission::Kind::Count, 0);
    RegistInfo(23, Mission::Kind::Count, 0);
    RegistInfo(24, Mission::Kind::Enemy, ENEMY_GROUP_BK);
    RegistInfo(25, Mission::Kind::Enemy, ENEMY_GROUP_GUN);
    RegistInfo(26, Mission::Kind::Count, 0);
    RegistInfo(27, Mission::Kind::Count, 0);
    RegistInfo(28, Mission::Kind::TimerGoal, 0);
    RegistInfo(29, Mission::Kind::Enemy, ENEMY_GROUP_BK);
    RegistInfo(30, Mission::Kind::Count, 0);
    RegistInfo(31, Mission::Kind::Enemy, ENEMY_GROUP_GUN);
    RegistInfo(32, Mission::Kind::Count, 0);
    RegistInfo(33, Mission::Kind::TimerGoal, 0);
    RegistInfo(34, Mission::Kind::Timer, 0);
    RegistInfo(35, Mission::Kind::Count, 0);
    RegistInfo(36, Mission::Kind::TimerGoal, 0);
    RegistInfo(37, Mission::Kind::Count, 0);
    RegistInfo(38, Mission::Kind::Count, 0);
    RegistInfo(39, Mission::Kind::Count, 0);
    RegistInfo(40, Mission::Kind::Timer, 0);
}

MissionFactory::~MissionFactory() {}

void MissionFactory::RegistInfo(int id, int kind, int group) {
    /* Not read afterwards: the original constructs it (pair's default constructor, USA (GUPE8P)
     * 0x8016C634) and assigns the insert's result to it (pair's operator=, 0x8016C594). Only an
     * assertion of the Xbox release reads it (0x22F56E). */
    std::pair<std::map<int, MissionInfo>::iterator, bool> result;
    result = m_infos.insert(std::pair<int, MissionInfo>(id, MissionInfo(kind, group)));
}

const MissionInfo *MissionFactory::GetInfo(int id) const {
    std::map<int, MissionInfo>::const_iterator it = m_infos.find(id);
    if (it == m_infos.end()) {
        return 0;
    }
    return &it->second;
}

void MissionFactory::SetInfo(int id, const MissionInfo &info) {
    std::map<int, MissionInfo>::iterator it = m_infos.find(id);
    if (it != m_infos.end()) {
        it->second = info;
    }
}

boost::shared_ptr<Mission::Mission> MissionFactory::CreateMission(int id,
                                                                  Mission::Type::Id type) const {
    boost::shared_ptr<Mission::Mission> mission;
    const MissionInfo *info = GetInfo(id);

    if (info) {
        switch (info->kind) {
        case Mission::Kind::Basic:
            mission = boost::shared_ptr<Mission::Mission>(new Mission::Mission(id, type));
            break;
        case Mission::Kind::Goal:
            mission = boost::shared_ptr<Mission::Mission>(new Mission::GoalMission(id, type));
            break;
        case Mission::Kind::Count:
            mission = boost::shared_ptr<Mission::Mission>(
                new Mission::CountMission(id, type, info->maxCount, info->failureCount, 0, 0));
            break;
        case Mission::Kind::Enemy:
            // The PS2 release (SLUS-21261) stores a word in the entry at 0x4292D8 but reads its
            // low byte for the group at 0x428488.
            mission = boost::shared_ptr<Mission::Mission>(new Mission::EnemyMission(
                id, type, static_cast<EnemyGroup>(info->group), info->maxCount, 0));
            break;
        case Mission::Kind::Timer:
            mission = boost::shared_ptr<Mission::Mission>(
                new Mission::TimerMission(id, type, info->maxCount));
            break;
        case Mission::Kind::TimerGoal:
            mission = boost::shared_ptr<Mission::Mission>(
                new Mission::TimerGoalMission(id, type, info->maxCount));
            break;
        case Mission::Kind::TimerCount:
            mission = boost::shared_ptr<Mission::Mission>(
                new Mission::TimerCountMission(id, type, info->maxCount, info->failureCount));
            break;
        case Mission::Kind::Ring:
            mission = boost::shared_ptr<Mission::Mission>(
                new Mission::RingMission(id, type, info->maxCount, 0));
            break;
        }
    }

    return mission;
}
