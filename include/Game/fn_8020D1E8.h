#ifndef GAME_FN_8020D1E8_H
#define GAME_FN_8020D1E8_H

/* Two queries on the missions of fn_8006D6A8's manager (Game/fn_8020D1E8.cpp; names are
 * placeholders). Each looks a mission up with fn_800740E4 and holds it in a locked shared pointer
 * for the calls it makes. A mission counts only when Mission::fn_8016AF38 returns 3, which an
 * EnemyMission does. */
extern "C" {
/* Returns a mask with bit id set for each id from 0 to 2 whose mission exists and is an
 * EnemyMission. */
int fn_8020D1E8(void);
/* For the mission of id when it exists and is an EnemyMission: fn_8016B238 minus
 * fn_8016B240(0). An EnemyMission keeps CountMission's versions of both, so this is
 * CountMission::field_0x8 minus CountMission::field_0x18 (offsets in the CountMission part, not
 * the Mission part). Otherwise -1.
 *
 * Unchecked: id must be 0, 1 or 2. fn_800740E4 reads the manager's shared pointer at 0x8 plus 8
 * times id without a range test, and only those three ids name its mission slots (0x8, 0x10 and
 * 0x18). */
int fn_8020D2A8(int id);
}

#endif
