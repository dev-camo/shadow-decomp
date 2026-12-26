/* Mission::EnemyMission (class name from RTTI, file name inferred). The first counter of
 * this CountMission tracks deaths in the group at 0x58. GetDeadCount uses the group as an
 * unchecked index from 0 to 2. Definitions are in reverse address order (deferred inlining). */
#include "Game/EnemyMission.h"
#include "Game/EnemyManager.h"

namespace Mission {

EnemyMission::EnemyMission(int id, int index, EnemyGroup group, int arg3, int arg4)
    : Mission(id, index), CountMission(id, index, arg3, 0, arg4, 0), m_group(group) {}

EnemyMission::~EnemyMission() {}

void EnemyMission::fn_8016AA98() {
    SetCount(EnemyManager::Instance()->GetDeadCount(m_group), 0);
}

int EnemyMission::fn_8016AF38() {
    return MISSION_KIND_ENEMY;
}

} // namespace Mission
