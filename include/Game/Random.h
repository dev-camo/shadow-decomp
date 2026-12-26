#ifndef GAME_RANDOM_H
#define GAME_RANDOM_H

#include <dolphin/types.h>

/* Random numbers from the SonicUSA::System::Random generator (class name from RTTI) that Random.cpp
 * constructs at startup (function names inferred). */

/* Returns a random float between min and max. */
float RandomRange(float min, float max);
/* Returns a random float from 0 to 1: below 1 before rounding to float, so the largest values round
 * to exactly 1. */
float RandomFloat();
/* Returns a random float from 0 up to and including 1. */
float RandomFloatInclusive();
/* Returns count times a random float like RandomFloat's, rounded down: normally 0 to count - 1, but
 * count when the float rounds to 1. */
u32 RandomInt(u32 count);

#endif
