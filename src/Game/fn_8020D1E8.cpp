/* Mission queries (placeholder file name; see Game/fn_8020D1E8.h). The bytes do not show where
 * this file starts: it is split from Game/WaitInitialize.cpp only because the two have nothing in
 * common. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/fn_8020D1E8.h"
#include "Game/Mission.h"
#include "Game/MissionManager.h"
#include "boost/shared_ptr.hpp"

int GetRemainingEnemyCount(Mission::Type::Id missionType) {
    boost::shared_ptr<Mission::Mission> mission =
        MissionManager::Instance()->GetMission(missionType).lock();

    if (mission.get() != 0 && mission->GetKind() == Mission::Kind::Enemy) {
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

        if (mission.get() != 0 && mission->GetKind() == Mission::Kind::Enemy) {
            mask |= 1 << i;
        }
    }
    return mask;
}
