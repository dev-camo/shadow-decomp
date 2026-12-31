#ifndef GAME_SOUND_SOUNDEFFECTRANGE_H
#define GAME_SOUND_SOUNDEFFECTRANGE_H

struct SE_TABLE;
struct Vector3;

/* The audio manager and its sound effect slots share these queries. The names come from two
 * static functions of IsndSE in an unstripped PS2 binary of Sonic Heroes. File name inferred. */

/* Returns the distance to the player with g_player1Id, or zero if that player is missing.
 * In two-player mode it takes the smaller of the distances to g_player1Id and g_player2Id,
 * using 9999999.0f for each missing player. Each player found requires a valid position
 * (the subtractions at USA (GUPE8P) 0x801D9A14, 0x801D9AAC and 0x801D9B5C). */
float GetDistanceFromOffsetVolume(const Vector3 *position);

/* Returns 100 times the record's range, or 400 for a zero range. SE_TABLE_RANGE_LIMIT
 * rejects positional sounds beyond this limit. GetOffsetVolume returns -127 at or beyond it. */
float GetRange(const SE_TABLE *entry);

#endif
