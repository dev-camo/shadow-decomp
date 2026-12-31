#ifndef GAME_MATH_RANDOM_H
#define GAME_MATH_RANDOM_H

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
/* Returns a random integer below count (0 when count is 0); under SHADOW_MATCHING the original
 * product can return count when RandomFloat() rounds to 1.0f. */
u32 RandomInt(u32 count);

#endif
