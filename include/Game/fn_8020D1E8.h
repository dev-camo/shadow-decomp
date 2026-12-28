#ifndef GAME_FN_8020D1E8_H
#define GAME_FN_8020D1E8_H

/* Two queries on the missions of MissionManager (Game/fn_8020D1E8.cpp; names inferred; both are
 * confirmed free functions in the North American Xbox release, at 0x230930 and 0x230850). Each
 * looks a mission up with fn_800740E4 and holds it in a locked shared pointer for the calls it
 * makes. A mission counts only when Mission::fn_8016AF38 returns Mission::Kind::Enemy, which an
 * EnemyMission does. */

/* Returns a mask with bit id set for each id from 0 to 2 whose mission exists and is an
 * EnemyMission. */
int GetEnemyMissionMask();
/* Returns how many enemies the EnemyMission of id still needs (target count minus defeated count),
 * or -1 when the mission does not exist or is not an EnemyMission. Specifically, computes
 * fn_8016B238 minus fn_8016B240(0); an EnemyMission keeps CountMission's versions of both
 * (CountMission::field_0x8 minus CountMission::field_0x18).
 *
 * Unchecked: id must be 0, 1 or 2. fn_800740E4 reads the manager's shared pointer at 0x8 plus 8
 * times id without a range test, and only those three ids name its mission slots (0x8, 0x10 and
 * 0x18). */
int GetRemainingEnemyCount(int id);

#endif
