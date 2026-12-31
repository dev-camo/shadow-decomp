#ifndef GAME_MISSION_ENEMYMISSIONQUERY_H
#define GAME_MISSION_ENEMYMISSIONQUERY_H

#include "Game/Mission/MissionType.h"

/* These queries identify enemy missions by testing GetKind against Mission::Kind::Enemy. Both
 * are free functions in the North American Xbox release (GetEnemyMissionMask at 0x230930 and
 * GetRemainingEnemyCount at 0x230850). The names are inferred. */

/* Returns a mask with the bit 1 << type for each Mission::Type whose mission is an EnemyMission. */
int GetEnemyMissionMask();
/* Returns how many enemies the EnemyMission of a type still needs (GetMaxCount less GetCount), or
 * -1 when the mission of that type does not exist or is not an EnemyMission. missionType is not
 * checked. */
int GetRemainingEnemyCount(Mission::Type::Id missionType);

#endif
