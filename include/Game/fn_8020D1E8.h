#ifndef GAME_FN_8020D1E8_H
#define GAME_FN_8020D1E8_H

#include "Game/MissionType.h"

/* Two queries on the missions of MissionManager (Game/fn_8020D1E8.cpp; names inferred; both are
 * confirmed free functions in the North American Xbox release, at 0x230930 and 0x230850). Only
 * missions whose GetKind returns Mission::Kind::Enemy count, which are EnemyMissions. */

/* Returns a mask with the bit 1 << type for each Mission::Type whose mission is an EnemyMission. */
int GetEnemyMissionMask();
/* Returns how many enemies the EnemyMission of a type still needs (GetMaxCount less GetCount), or
 * -1 when the mission of that type does not exist or is not an EnemyMission. missionType is not
 * checked. */
int GetRemainingEnemyCount(Mission::Type::Id missionType);

#endif
