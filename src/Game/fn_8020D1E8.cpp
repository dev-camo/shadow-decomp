/* Mission queries (placeholder file name; see Game/fn_8020D1E8.h). The bytes do not show where
 * this file starts: it is split from Game/WaitInitialize.cpp only because the two have nothing in
 * common. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/fn_8020D1E8.h"
#include "Game/Mission.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/UnkManager_8006D6A8.h"
#include "boost/shared_ptr.hpp"

int fn_8020D2A8(int id) {
    boost::shared_ptr<Mission::Mission> mission =
        fn_800740E4(UnkManager_8006D6A8::Instance(), id).lock();

    if (mission.get() != 0 && mission->fn_8016AF38() == MISSION_KIND_ENEMY) {
        return mission->fn_8016B238() - mission->fn_8016B240(0);
    }
    return -1;
}

int fn_8020D1E8(void) {
    UnkManager_8006D6A8 *manager = UnkManager_8006D6A8::Instance();
    int mask = 0;

    for (int i = 0; i < 3; i++) {
        boost::shared_ptr<Mission::Mission> mission = fn_800740E4(manager, i).lock();

        if (mission.get() != 0 && mission->fn_8016AF38() == MISSION_KIND_ENEMY) {
            mask |= 1 << i;
        }
    }
    return mask;
}
