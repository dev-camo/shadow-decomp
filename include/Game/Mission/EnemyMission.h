#ifndef GAME_MISSION_ENEMYMISSION_H
#define GAME_MISSION_ENEMYMISSION_H

#include "Game/Mission/CountMission.h"
#include "Game/Enemy/EnemyGroup.h"
#include "layout_check.h"

namespace Mission {

/* Mission::EnemyMission (class name from RTTI, with Mission::CountMission as its base): the mission
 * of Kind::Enemy, a CountMission that counts the dead enemies of a group, 0xA0 bytes with its
 * Mission part. It cannot fail by counting. The signatures and the member's name are inferred. */
class EnemyMission : public CountMission {
  public:
    EnemyMission(int id, Type::Id type, EnemyGroup group, int maxCount, int startCount);
    virtual ~EnemyMission();
    virtual int GetKind();
    /* Sets the count to the number of dead enemies of m_group. EnemyManager::GetDeadCount does not
     * check the group, which must be from 0 to 2. */
    virtual void OnUpdate(float dt);

    /* 0x58 */ EnemyGroup m_group;
};
CHECK_SIZEOF(EnemyMission, 0xA0);

} // namespace Mission

#endif
