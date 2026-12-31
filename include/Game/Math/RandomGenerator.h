#ifndef GAME_MATH_RANDOMGENERATOR_H
#define GAME_MATH_RANDOMGENERATOR_H

#include <dolphin/types.h>
#include "layout_check.h"

/* A random number generator with 128 bits of state (the names of the class and its members are
 * inferred). Its only user is GadgetCrash3D, which scatters the pieces of a broken object with it;
 * Random.h has the game's global generator.
 *
 * Each step shifts 32 new bits into the state. A new bit is the exclusive or of the bits 62 and 127
 * places before it. */
class RandomGenerator {
  public:
    /* Matching workaround: an inferred inline constructor, of which no copy is known.
     * GadgetCrash3D::Initialize calls SetSeed only when operator new has returned memory (USA
     * (GUPE8P) 0x8015F030), as for a constructor, but it stores the pointer from operator new
     * (0x8015F04C) and not a constructor's result, and neither the copy of SetSeed in the North
     * American Xbox release (0x311B90) nor the one in the PS2 release (SLUS-21261, 0x66C090)
     * returns the object as their constructors do. Revisit when a release with a copy turns up. */
    RandomGenerator(u32 seed) {
        SetSeed(seed);
    }

    /* Makes the four words of the state from seed. */
    void SetSeed(u32 seed);
    /* Returns the upper 31 of the next 32 bits as a float from 0 up to but excluding 1 before
     * rounding to float; the largest values round to 1. */
    float NextFloat();

    /* 0x00 */ u32 m_state[4]; /* the newest word first */
};
CHECK_SIZEOF(RandomGenerator, 0x10);

#endif
