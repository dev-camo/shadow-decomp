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
 * array gives and separate members or a pair struct do not. What the state holds is not
 * established.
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
    /* USA (GUPE8P) 0x8040DD24: clears the words and halfwords and stores lbl_805FAD90 in the four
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
 * run (meaning unknown). */
typedef struct Fn8040DB6CEntry {
    /* 0x00 */ Fn8040DD24State state;
    /* 0x28 */ int field_0x28;
} Fn8040DB6CEntry;
CHECK_SIZEOF(Fn8040DB6CEntry, 0x2C);

#ifdef __cplusplus
extern "C" {
#endif
/* Returns &base[index]. */
Fn8040DB6CEntry *fn_8040DB6C(Fn8040DB6CEntry *base, unsigned int index);
/* Resets state as its constructor does, storing the members in reverse order (behaviour from its
 * body; placeholder name). fn_8034997C calls it on the merged state when either selector is 2 or
 * more. */
void fn_8040DCE8(Fn8040DD24State *state);
/* Returns &entry->state (behaviour from its body; placeholder name). Defined in
 * Game/fn_80332918.cpp; PAL (GUPP8P) keeps it for its other callers. */
const Fn8040DD24State *fn_80333094(const Fn8040DB6CEntry *entry);
#ifdef __cplusplus
}

/* The object that holds the array (placeholder name after its constructor). The constructor
 * (0x8040DC5C) constructs the four elements with fn_8040DCB0 and clears the words at 0xB0 and
 * 0xB4; the destructor (0x8040DB80) deletes the object at 0xB4 through its vtable when it is not
 * null and destroys the elements with fn_8040DC20. Its one instance is constructed on first use
 * by fn_80009208. Recovered view: only the elements and the count at 0xB0 are mapped (name
 * inferred). The size is the 0xBC bytes before the next file's .bss in every region (the last
 * word may be alignment padding: no code found accesses 0xB8). */
class UnkEntryArray_8040DC5C {
  public:
    UnkEntryArray_8040DC5C();
    ~UnkEntryArray_8040DC5C();

    /* 0x00 */ Fn8040DB6CEntry m_entries[4];
    /* The number of elements fn_8040DB78 returns (meaning inferred; the constructor clears it). */
    /* 0xB0 */ unsigned int field_0xB0;
    /* 0xB4 */ unsigned char field_0xB4[0xBC - 0xB4];

  private:
    /* Copying is disabled (inferred; no copy is found): the destructor deletes the object at
     * 0xB4, so a member-wise copy of this view would delete it twice. */
    UnkEntryArray_8040DC5C(const UnkEntryArray_8040DC5C &);
    UnkEntryArray_8040DC5C &operator=(const UnkEntryArray_8040DC5C &);
};
CHECK_SIZEOF(UnkEntryArray_8040DC5C, 0xBC);

/* Returns the one UnkEntryArray_8040DC5C, constructed at the first call (0x80009208, defined in
 * Game/CameraModeMtnViewer.cpp; placeholder name). */
extern "C" UnkEntryArray_8040DC5C *fn_80009208(void);
/* Returns array->field_0xB0 (behaviour from its body; placeholder name). */
extern "C" unsigned int fn_8040DB78(UnkEntryArray_8040DC5C *array);
/* Reads the elements' input from the object at 0xB4 through its vtable (placeholder name; behaviour
 * from its body, which is not decompiled). */
extern "C" void fn_8040D9EC(UnkEntryArray_8040DC5C *array);
#endif

#endif
