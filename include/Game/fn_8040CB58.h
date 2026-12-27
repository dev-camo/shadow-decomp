#ifndef GAME_FN_8040CB58_H
#define GAME_FN_8040CB58_H

#include "layout_check.h"

// Placeholder class name; the original name is unknown.
class Unk8040CB2C {
  public:
    /* Matching workaround: an inferred inline constructor, of which no copy is known.
     * GadgetCrash3D::Initialize calls fn_8040CB2C only when operator new has returned memory (USA
     * (GUPE8P) 0x8015F030), as for a constructor, but it stores the pointer from operator new
     * (0x8015F04C) and not a constructor's result, and neither the copy of fn_8040CB2C in the North
     * American Xbox release (0x311B90) nor the one in the PS2 release (SLUS-21261, 0x66C090)
     * returns the object as their constructors do. Revisit when a release with a copy turns up. */
    Unk8040CB2C(unsigned int value) {
        fn_8040CB2C(value);
    }

    // Sets the four-word state from value (behaviour inferred).
    void fn_8040CB2C(unsigned int value);

    // Advances the four-word state and returns a float (behaviour inferred).
    float fn_8040CB58();

    /* 0x00 */ unsigned int m_words[4];
};
CHECK_SIZEOF(Unk8040CB2C, 0x10);

#endif
