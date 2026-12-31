/* Mission::EnemyMission (class name from RTTI, file name inferred): a mission that counts the dead
 * enemies of a group. Definitions are in reverse address order (deferred inlining). */
#include "Game/Mission/EnemyMission.h"
#include "Game/Enemy/EnemyManager.h"

namespace Mission {

EnemyMission::EnemyMission(int id, Type::Id type, EnemyGroup group, int maxCount, int startCount)
    : Mission(id, type), CountMission(id, type, maxCount, 0, startCount, 0), m_group(group) {}

EnemyMission::~EnemyMission() {}

void EnemyMission::OnUpdate(float dt) {
    SetCount(EnemyManager::Instance()->GetDeadCount(m_group), Counter::Success);
}

int EnemyMission::GetKind() {
    return Kind::Enemy;
}

} // namespace Mission
