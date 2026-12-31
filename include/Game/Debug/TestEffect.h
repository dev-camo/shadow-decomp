#ifndef GAME_DEBUG_TESTEFFECT_H
#define GAME_DEBUG_TESTEFFECT_H

struct GroundRecord;

/* Passes the ground record and size to AddShadow. The name is inferred from the arguments.
 * The file name follows the adjacent TestEffect class in the E3 2005 prototype (G9SJ8P). */
void AddGroundShadow(GroundRecord *ground, float size);

#endif
