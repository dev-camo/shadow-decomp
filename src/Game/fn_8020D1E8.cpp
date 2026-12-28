/* Mission queries (placeholder file name; see Game/fn_8020D1E8.h). The bytes do not show where
 * this file starts: it is split from Game/WaitInitialize.cpp only because the two have nothing in
 * common. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/fn_8020D1E8.h"
#include "Game/Mission.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/MissionManager.h"
#include "boost/shared_ptr.hpp"

int GetRemainingEnemyCount(int id) {
    boost::shared_ptr<Mission::Mission> mission =
        fn_800740E4(MissionManager::Instance(), id).lock();

    if (mission.get() != 0 && mission->fn_8016AF38() == Mission::Kind::Enemy) {
        return mission->fn_8016B238() - mission->fn_8016B240(0);
    }
    return -1;
}

int GetEnemyMissionMask() {
    MissionManager *manager = MissionManager::Instance();
    int mask = 0;

    for (int i = 0; i < 3; i++) {
        boost::shared_ptr<Mission::Mission> mission = fn_800740E4(manager, i).lock();

        if (mission.get() != 0 && mission->fn_8016AF38() == Mission::Kind::Enemy) {
            mask |= 1 << i;
        }
    }
    return mask;
}
