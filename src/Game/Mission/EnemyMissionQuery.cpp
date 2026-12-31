/* The file name and boundary are inferred. On GameCube the queries lie between WaitInitialize
 * and the Knuckles NPC's motion code. In the North American Xbox release they lie between
 * MissionManager::CompleteGoalMission (0x230540) and the RingMission constructor (0x230AA0).
 * With deferred inlining the compiler emits the last definition first. */
#include "Game/Mission/EnemyMissionQuery.h"
#include "Game/Mission/Mission.h"
#include "Game/Mission/MissionManager.h"
#include "boost/shared_ptr.hpp"

int GetRemainingEnemyCount(Mission::Type::Id missionType) {
    boost::shared_ptr<Mission::Mission> mission =
        MissionManager::Instance()->GetMission(missionType).lock();

    if (mission && mission->GetKind() == Mission::Kind::Enemy) {
        return mission->GetMaxCount() - mission->GetCount(Mission::Counter::Success);
    }
    return -1;
}

int GetEnemyMissionMask() {
    MissionManager *manager = MissionManager::Instance();
    int mask = 0;

    for (int i = 0; i < Mission::Type::Count; i++) {
        boost::shared_ptr<Mission::Mission> mission =
            manager->GetMission(static_cast<Mission::Type::Id>(i)).lock();

        if (mission && mission->GetKind() == Mission::Kind::Enemy) {
            mask |= 1 << i;
        }
    }
    return mask;
}
