#ifndef GAME_FN_8040DB6C_H
#define GAME_FN_8040DB6C_H

#include "layout_check.h"

/* The first 0x28 bytes of each element of the array that fn_8040DB6C indexes (placeholder name):
 * fn_8040DD24 sets it up and the element's constructor calls it on the element before storing
 * the word that follows. Recovered view: fn_8040DD24 clears the four words at 0x00-0x0C and sets
 * the floats; of the readers, the camera mode's update at USA (GUPE8P) 0x80008E2C tests bits of
 * the first word and reads the four floats, which it uses as two pairs of signed amounts, and the
 * PAL (GUPP8P) 50/60 Hz selection screen ORs the word at 0x08 of the elements whose word at 0x28
 * is 0. The singleton of fn_80051734 (Game/UnkObject_80051734.h) holds six of these states, which
 * the camera modes and vehicles read. 0x18 and 0x24 hold two signed halfwords each: fn_8040DD24
 * clears them with halfword stores, and the input update (USA 0x80349D40) compares their absolute
 * values. They are arrays because the whole-state copies move each pair as one word, which an
 * array gives and separate members or a pair struct do not. The poll updates
 * the four words with held, inverted, newly pressed and newly released button masks.
 * The floats are two 8-byte pairs: a whole-state copy (UnkProgressiveSel_80332E7C::ReadInput and
 * the copy at USA 0x803499C4) moves each pair as two words, which a plain pair struct gives and
 * four separate float members do not. */

/* One pair of floats in Fn8040DD24State (placeholder name; the camera mode uses the pairs as
 * two-axis amounts). A plain aggregate: a constructor would make the state's default
 * construction a call. */
typedef struct Fn8040DD24Pair {
    /* 0x0 */ float x;
    /* 0x4 */ float y;
} Fn8040DD24Pair;
CHECK_SIZEOF(Fn8040DD24Pair, 0x8);

typedef struct Fn8040DD24State {
#ifdef __cplusplus
    /* USA (GUPE8P) 0x8040DD24: clears the words and halfwords and stores 0.0f in the four
     * floats, in member order. UnkObject_80051734's constructor passes it to __construct_array,
     * so it is the default constructor. */
    Fn8040DD24State();
#endif

    /* 0x00 */ unsigned int flags;
    /* 0x04 */ unsigned int field_0x4;
    /* The PAL (GUPP8P) 50/60 Hz selection screen ORs this word of every element whose word at
     * 0x28 is 0 and tests bits 0x401, 0x200 and 0x100 of the result; the USA and Japan
     * progressive mode question tests the same bits of the first such element (meaning
     * inferred: confirm, next and previous). */
    /* 0x08 */ unsigned int field_0x8;
    /* 0x0C */ unsigned int field_0xC;
    /* 0x10 */ Fn8040DD24Pair field_0x10;
    /* 0x18 */ short field_0x18[2];
    /* 0x1C */ Fn8040DD24Pair field_0x1C;
    /* 0x24 */ short field_0x24[2];
} Fn8040DD24State;
CHECK_SIZEOF(Fn8040DD24State, 0x28);
CHECK_OFFSETOF(Fn8040DD24State, field_0x1C, 0x1C);
CHECK_OFFSETOF(Fn8040DD24State, field_0x24, 0x24);

/* One 44-byte element of the array that fn_8040DB6C indexes (placeholder name): the state and
 * a word that the element's constructor (0x8040DCB0) sets to 1 after the state's constructor has
 * run. This is the previous status used by the poll to suppress initial edges. */
typedef struct Fn8040DB6CEntry {
#ifdef __cplusplus
    Fn8040DB6CEntry();
    ~Fn8040DB6CEntry();
#endif

    /* 0x00 */ Fn8040DD24State state;
    /* 0x28 */ int field_0x28;
} Fn8040DB6CEntry;
CHECK_SIZEOF(Fn8040DB6CEntry, 0x2C);

#ifdef __cplusplus
extern "C" {
#endif
/* Resets state as its constructor does, storing each group in reverse order (behaviour from its
 * body; placeholder name). fn_8034997C calls it on the merged state when either selector is 2 or
 * more. */
void fn_8040DCE8(Fn8040DD24State *state);
/* Returns &entry->state (behaviour from its body; placeholder name). Defined in
 * Game/fn_80332918.cpp; PAL (GUPP8P) keeps it for its other callers. */
const Fn8040DD24State *fn_80333094(const Fn8040DB6CEntry *entry);
#ifdef __cplusplus
}

#endif

#endif
