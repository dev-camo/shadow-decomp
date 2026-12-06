#ifndef GAME_UNKOBJECT_800BB74C_H
#define GAME_UNKOBJECT_800BB74C_H

#include <dolphin/types.h>
#include "layout_check.h"

/* One of the three 0x18-byte parts at 0x4 of a UnkRecord_801E5684 (placeholder name). Only the
 * byte at 0x0 is mapped: folderStoryRoute draws a route line in its lit colour when the byte of
 * the line's part is non-zero, and dims a stage whose three parts all have it clear (meaning
 * unknown). */
struct UnkPart_801E5684 {
    /* 0x00 */ u8 field_0x0;
    /* 0x01 */ u8 field_0x1[0x18 - 0x1];
};
CHECK_SIZEOF(UnkPart_801E5684, 0x18);

/* One of the 0x3B records of 0x60 bytes that fn_801E5614 constructs with fn_801E5684 (placeholder
 * name after that constructor; the original class is unknown). Only the three parts at 0x4 and
 * the five words at 0x4C are mapped: fn_801E51E4 sets the words to -1 in every record, and the
 * SECRETKEY gadget's file copies its key list to and from the record that
 * lbl_8057D6A0.field_0xA8.field_0x4 selects. */
struct UnkRecord_801E5684 {
    /* 0x00 */ u8 field_0x0[0x4];
    /* 0x04 */ UnkPart_801E5684 field_0x4[3];
    /* 0x4C */ s32 field_0x4C[5];
};
CHECK_SIZEOF(UnkRecord_801E5684, 0x60);

/* A halfword of flag bits (placeholder name; the original class is unknown). fn_801E57F8 clears
 * the halfword; the constructor of the object at 0x30 of UnkObject_800BB74C calls it for the two
 * members that have this type. */
class UnkFlags_800BBDD8 {
  public:
    /* Whether the bit is set (name unknown; 0x800BBDD8 in the USA release, after
     * folderStoryRoute's constructor). */
    bool fn_800BBDD8(int bit) const;

    /* 0x0 */ u16 field_0x0;
};
CHECK_SIZEOF(UnkFlags_800BBDD8, 0x2);

/* The 0x3EB8-byte static object (at 0x80576958 in the USA release) that fn_800BB74C constructs and
 * caches on first use (placeholder name; the original class is unknown). The words at 0x30 and
 * 0x34 and the record array belong to the object that fn_801E5614 constructs at 0x30 (its array
 * starts at that object's 0x78); this view maps them at their offsets from the start of the outer
 * object, with the flag halfwords at 0xA4 and 0x1710. */
class UnkObject_800BB74C {
  public:
    /* The constructor (0x801E559C in the USA release). */
    UnkObject_800BB74C();

    /* 0x0000 */ u8 field_0x0[0x30];
    /* The index of the last used word of field_0x34: folderStoryRoute reads the words 0 to this
     * index (meaning unknown). fn_802D1118 (0x802D1174 in the USA release) and fn_802D20C0
     * (0x802D2144) store 0 in one branch each; fn_80204D00 stores a record number at this index,
     * adds 1 (0x80204D94) and stores another at the new index, with no upper bound check. The index
     * must be at most 0x17: folderStoryRoute indexes field_0x34 with 0 to it unchecked (0x800BB5E0
     * and 0x800BB8B4). */
    /* 0x0030 */ s32 field_0x30;
    /* Record numbers (the index of a UnkRecord_801E5684 and of a UnkRecord_80176C3C).
     * folderStoryRoute marks the stages whose number is among them. Its line code skips the
     * numbers above 0x1B and colours the line node between the stages of each two consecutive
     * remaining ones 0xFFFFFFC0 when the scene has that node (meaning unknown). The copy assignment
     * of the object at 0x30 (fn_801E53C4) copies field_0x30 alone, these 0x18 words as one block
     * (0x801E53F0) and then the four words at 0x94 to 0xA0 one by one (0x801E5404 to
     * 0x801E5428). */
    /* 0x0034 */ s32 field_0x34[0x18];
    /* fn_80204D00 stores the word at 0x20 of entry 0 of fn_80079808's manager here (0x80204E40),
     * in the branch where it also extends field_0x34: the word at 0xCC of lbl_8057D6A0 is 1 and
     * bit 0x10 of the word at 0x8 of the current stage record is clear (meaning unknown). */
    /* 0x0094 */ s32 field_0x94;
    /* In the same branch, fn_80204D00 stores the word at 0x10 of fn_80074470's manager here when
     * the byte at 0xB1 of lbl_8057D6A0 is clear (0x80204DE0; meaning unknown). */
    /* 0x0098 */ s32 field_0x98;
    /* fn_80204D00 adds 1 to it when the byte at 0x125 of lbl_8057D6A0 is set (0x80204E60; meaning
     * unknown). */
    /* 0x009C */ s32 field_0x9C;
    /* fn_80204D00 (0x80204E74) and TPauseManager's fn_801E3120 (answer 2 of fn_802E58B4) and
     * fn_801E333C (pause text entry 2) store the word at 0x20 of entry 0 of fn_80079808's manager
     * here when the byte at 0x125 of lbl_8057D6A0 is set (meaning unknown). */
    /* 0x00A0 */ s32 field_0xA0;
    /* The constructor of the object at 0x30 clears it with fn_801E57F8, as it does
     * field_0x1710 (the type is inferred from that). */
    /* 0x00A4 */ UnkFlags_800BBDD8 field_0xA4;
    /* 0x00A6 */ u8 field_0xA6[0xA8 - 0xA6];
    /* 0x00A8 */ UnkRecord_801E5684 field_0xA8[0x3B];
    /* 0x16C8 */ u8 field_0x16C8[0x1710 - 0x16C8];
    /* 0x1710 */ UnkFlags_800BBDD8 field_0x1710;
    /* 0x1712 */ u8 field_0x1712[0x3EB8 - 0x1712];
};
CHECK_OFFSETOF(UnkObject_800BB74C, field_0xA4, 0xA4);
CHECK_OFFSETOF(UnkObject_800BB74C, field_0xA8, 0xA8);
CHECK_SIZEOF(UnkObject_800BB74C, 0x3EB8);

/* The pointer that fn_800BB74C caches (placeholder name; 0x805EE014 in the USA release). */
extern UnkObject_800BB74C *lbl_805EE014;

extern "C" {
/* Returns the object, constructing it on first use. */
UnkObject_800BB74C *fn_800BB74C(void);
/* For each of the 78 name and number pairs at USA 0x804D2470 whose name equals name, passes the
 * address of the object's member at 0x1714 and the pair's number to fn_801E5798, which sets that
 * bit in the words there (behaviour from the bodies; the purpose and the void return are inferred).
 * The names in the table are .adx file names; the audio manager's fn_801D524C passes it the BGM
 * file name it also gives fn_801D7F2C. */
void fn_801E4F70(UnkObject_800BB74C *object, const char *name);
}

#endif
