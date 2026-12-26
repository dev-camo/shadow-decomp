#ifndef GAME_FN_8040DB6C_H
#define GAME_FN_8040DB6C_H

#include "layout_check.h"

/* The first 0x28 bytes of each element of the array that UnkEntryArray_8040DC5C::GetEntry indexes
 * (placeholder name): Fn8040DD24State::Fn8040DD24State() sets it up and the element's constructor
 * calls it on the element before storing the word that follows. Recovered view: the constructor
 * clears the four words at 0x00-0x0C and sets the floats; of the readers, the camera mode's update
 * at USA (GUPE8P) 0x80008E2C tests bits of the first word and reads the four floats, which it uses
 * as two pairs of signed amounts, and the PAL (GUPP8P) 50/60 Hz selection screen ORs the word at
 * 0x08 of the elements whose word at 0x28 is 0. The singleton of fn_80051734
 * (Game/UnkObject_80051734.h) holds six of these states, which the camera modes and vehicles read.
 * 0x18 and 0x24 hold two signed halfwords each: the constructor clears them with halfword stores,
 * and the input update (USA 0x80349D40) compares their absolute values. The poll updates the four
 * words with held, inverted, newly pressed and newly released button masks. */

/* One stick (type and roles inferred). NormalizeStick reads the two signed raw axes at
 * +8 and +0xA and writes their normalized values at +0 and +4. */
typedef struct Fn8040DD24Stick {
    /* 0x0 */ float x;
    /* 0x4 */ float y;
    /* 0x8 */ short raw[2];
} Fn8040DD24Stick;
CHECK_SIZEOF(Fn8040DD24Stick, 0xC);
CHECK_OFFSETOF(Fn8040DD24Stick, raw, 0x8);

typedef struct Fn8040DD24State {
#ifdef __cplusplus
    /* USA (GUPE8P) 0x8040DD24: clears the words and halfwords and stores 0.0f in the four
     * floats, in member order. UnkObject_80051734's constructor passes it to __construct_array,
     * so it is the default constructor. */
    Fn8040DD24State();
    /* Resets the state as its constructor does, storing each group in reverse order (name and
     * behaviour inferred; confirmed member function in the North American Xbox release at
     * 0x310C50). UnkEntryArray_8040DC5C::Update calls it for every sample status other than 0, 2,
     * and 3, and UnkObject_80051734::Update calls it on the merged state when either selector is 2
     * or more. */
    void Reset();
#endif

    /* 0x00 */ unsigned int flags;
    /* 0x04 */ unsigned int field_0x4;
    /* The PAL (GUPP8P) 50/60 Hz selection screen ORs this word of every element whose word at
     * 0x28 is 0 and tests bits 0x401, 0x200 and 0x100 of the result; the USA and Japan
     * progressive mode question tests the same bits of the first such element (meaning
     * inferred: confirm, next and previous). */
    /* 0x08 */ unsigned int field_0x8;
    /* 0x0C */ unsigned int field_0xC;
    /* 0x10 */ Fn8040DD24Stick field_0x10;
    /* 0x1C */ Fn8040DD24Stick field_0x1C;
} Fn8040DD24State;
CHECK_SIZEOF(Fn8040DD24State, 0x28);
CHECK_OFFSETOF(Fn8040DD24State, field_0x1C, 0x1C);
CHECK_OFFSETOF(Fn8040DD24State, field_0x10, 0x10);

/* One 44-byte element of the array that UnkEntryArray_8040DC5C::GetEntry indexes (placeholder
 * name): the state and a word that the element's constructor (0x8040DCB0) sets to 1 after the
 * state's constructor has run. This is the previous status used by the poll to suppress initial
 * edges. */
typedef struct Fn8040DB6CEntry {
#ifdef __cplusplus
    Fn8040DB6CEntry();
    ~Fn8040DB6CEntry();
#endif

    /* 0x00 */ Fn8040DD24State state;
    /* 0x28 */ int field_0x28;
} Fn8040DB6CEntry;
CHECK_SIZEOF(Fn8040DB6CEntry, 0x2C);

/* Converts raw[0] and raw[1] into x and y using the supplied dead zone and range (name inferred;
 * inlined into UnkEntryArray_8040DC5C::Update in the North American Xbox release at
 * 0x310E77..0x310F24). The GameCube implementation supplies a nonzero divisor for each stick. */
void NormalizeStick(Fn8040DD24Stick *stick, short deadZone, short range);
/* Returns &entry->state (name and behaviour inferred from its body). Defined in
 * Game/ProgressiveSel.cpp; PAL (GUPP8P) keeps it for its other callers. */
const Fn8040DD24State *GetPadEntryState(const Fn8040DB6CEntry *entry);

#endif
