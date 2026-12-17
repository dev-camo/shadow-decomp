#ifndef GAME_UNKOBJECT_800BB74C_H
#define GAME_UNKOBJECT_800BB74C_H

#include <dolphin/types.h>
#include "Game/UnkGameTime_801E45A4.h"
#include "layout_check.h"

/* One of the three 0x18-byte parts at 0x4 of a UnkRecord_801E5684 (placeholder name). The
 * compiler-generated constructor (0x801E56CC in the USA release) only constructs the time, and the
 * generated copy assignment (0x801E5540) copies the members one by one. folderStoryRoute draws a
 * route line in its lit colour when field_0x0 of the line's part is non-zero, and dims a stage
 * whose three parts all have it clear (meaning unknown). */
struct UnkPart_801E5684 {
    /* 0x00 */ u8 field_0x0;
    /* UnkObject_800BB74C::fn_801E51E4 stores 4 here in every part (meaning unknown). */
    /* 0x04 */ s32 field_0x4;
    /* UnkObject_800BB74C::fn_801E51E4 sets it to 99 minutes, 59 seconds and 99 centiseconds. */
    /* 0x08 */ UnkGameTime_801E45A4 field_0x8;
    /* 0x14 */ s32 field_0x14;
};
CHECK_SIZEOF(UnkPart_801E5684, 0x18);

/* One of the 0x3B records of 0x60 bytes of UnkObject_801E5614 (placeholder name after the
 * compiler-generated constructor at 0x801E5684, which constructs the three parts; the original
 * class is unknown). The generated copy assignment is at 0x801E54B8. */
struct UnkRecord_801E5684 {
    /* The number of words of field_0x4C that are not -1 (0x801E5700; the name is unknown). */
    int fn_801E5700() const;

    /* 0x00 */ s32 field_0x0;
    /* 0x04 */ UnkPart_801E5684 field_0x4[3];
    /* UnkObject_800BB74C::fn_801E51E4 sets the five words to -1 in every record, and the
     * SECRETKEY gadget's file copies its key list to and from the record that
     * lbl_8057D6A0.field_0xA8.field_0x4 selects. */
    /* 0x4C */ s32 field_0x4C[5];
};
CHECK_SIZEOF(UnkRecord_801E5684, 0x60);

/* A halfword of flag bits (placeholder name; the original class is unknown). */
class UnkFlags_800BBDD8 {
  public:
    /* Clears every bit (0x801E57F8 in the USA release). */
    UnkFlags_800BBDD8();
    /* Copies the halfword (0x801E5804). */
    UnkFlags_800BBDD8 &operator=(const UnkFlags_800BBDD8 &other);

    /* Whether the bit is set (name unknown; 0x800BBDD8 in the USA release, after
     * folderStoryRoute's constructor). */
    bool fn_800BBDD8(int bit) const;
    /* Clears the bit (0x801E5810; the name is unknown). The bit number is not range checked. */
    void fn_801E5810(int bit);
    /* Sets the bit and returns *this (0x801E5828; the name is unknown). The bit number is not
     * range checked. */
    UnkFlags_800BBDD8 &fn_801E5828(int bit);

    /* 0x0 */ u16 field_0x0;
};
CHECK_SIZEOF(UnkFlags_800BBDD8, 0x2);

/* 0x200 flag bits in sixteen words (placeholder name after its constructor; the original class is
 * unknown). */
class UnkBits_801E5734 {
  public:
    /* Clears every word (0x801E5734 in the USA release). */
    UnkBits_801E5734();
    /* Copies the sixteen words (0x801E5754). */
    UnkBits_801E5734 &operator=(const UnkBits_801E5734 &other);

    /* Whether the bit is set (0x801E5774; the name is unknown). The bit number is not range
     * checked: valid numbers are 0 to 0x1FF. */
    bool fn_801E5774(u32 bit) const;
    /* Sets the bit (0x801E5798; the name is unknown), with the same unchecked range. */
    void fn_801E5798(u32 bit);

    /* 0x00 */ u32 field_0x0[0x10];
};
CHECK_SIZEOF(UnkBits_801E5734, 0x40);

/* Eight words that are cleared and copied like those of UnkBits_801E5734 (placeholder name after
 * its constructor; the original class is unknown). The functions of this file only clear and copy
 * them; none tests or sets a bit. */
class UnkBits_801E57B8 {
  public:
    /* Clears every word (0x801E57B8 in the USA release). */
    UnkBits_801E57B8();
    /* Copies the eight words (0x801E57D8). */
    UnkBits_801E57B8 &operator=(const UnkBits_801E57B8 &other);

    /* 0x00 */ u32 field_0x0[8];
};
CHECK_SIZEOF(UnkBits_801E57B8, 0x20);

/* The 0x1744-byte object at 0x30 of a UnkObject_801E55E0 (placeholder name after its
 * constructor at 0x801E5614 in the USA release; the original class is unknown).
 * The generated copy assignment (0x801E53C4) copies field_0x0 alone, field_0x4 as one block and
 * the other members one by one. */
struct UnkObject_801E5614 {
    /* Constructs the members; the body is empty (0x801E5614). */
    UnkObject_801E5614();

    /* The index of the last used word of field_0x4: folderStoryRoute reads the words 0 to this
     * index (meaning unknown). fn_802D1118 (0x802D1174 in the USA release) and fn_802D20C0
     * (0x802D2144) store 0 in one branch each; fn_80204D00 stores a record number at this index,
     * adds 1 (0x80204D94) and stores another at the new index, with no upper bound check. The index
     * must be at most 0x17: folderStoryRoute indexes field_0x4 with 0 to it unchecked (0x800BB5E0
     * and 0x800BB8B4). */
    /* 0x0000 */ s32 field_0x0;
    /* Record numbers (the index of a UnkRecord_801E5684 and of a UnkRecord_80176C3C).
     * folderStoryRoute marks the stages whose number is among them. Its line code skips the
     * numbers above 0x1B and colours the line node between the stages of each two consecutive
     * remaining ones 0xFFFFFFC0 when the scene has that node (meaning unknown).
     * UnkObject_800BB74C::fn_801E51E4 stores 5 in the first word of an object that it clears. */
    /* 0x0004 */ s32 field_0x4[0x18];
    /* fn_80204D00 stores the word at 0x20 of entry 0 of fn_80079808's manager here (0x80204E40),
     * in the branch where it also extends field_0x4: the word at 0xCC of lbl_8057D6A0 is 1 and
     * bit 0x10 of the word at 0x8 of the current stage record is clear (meaning unknown). */
    /* 0x0064 */ s32 field_0x64;
    /* In the same branch, fn_80204D00 stores the word at 0x10 of fn_80074470's manager here when
     * the byte at 0xB1 of lbl_8057D6A0 is clear (0x80204DE0; meaning unknown). fn_801E5040
     * compares it with 3 and 5 for record number 0x27. */
    /* 0x0068 */ s32 field_0x68;
    /* fn_80204D00 adds 1 to it when the byte at 0x125 of lbl_8057D6A0 is set (0x80204E60; meaning
     * unknown). */
    /* 0x006C */ s32 field_0x6C;
    /* fn_80204D00 (0x80204E74) and TPauseManager's fn_801E3120 (answer 2 of fn_802E58B4) and
     * fn_801E333C (pause text entry 2) store the word at 0x20 of entry 0 of fn_80079808's manager
     * here when the byte at 0x125 of lbl_8057D6A0 is set (meaning unknown). */
    /* 0x0070 */ s32 field_0x70;
    /* 0x0074 */ UnkFlags_800BBDD8 field_0x74;
    /* 0x0078 */ UnkRecord_801E5684 field_0x78[0x3B];
    /* 0x1698 */ u8 field_0x1698;
    /* 0x1699 */ u8 field_0x1699;
    /* 0x169C */ s32 field_0x169C;
    /* fn_801E515C returns whether the bit of its row number is set here (meaning unknown). */
    /* 0x16A0 */ UnkBits_801E5734 field_0x16A0;
    /* 0x16E0 */ UnkFlags_800BBDD8 field_0x16E0;
    /* One bit for each of the 55 numbers of the file name table: fn_801E4F70 sets the bit of a
     * BGM or movie file name, and fn_801E4FE0 returns a number's BGM file name only when its bit
     * is set. */
    /* 0x16E4 */ UnkBits_801E5734 field_0x16E4;
    /* 0x1724 */ UnkBits_801E57B8 field_0x1724;
};
CHECK_SIZEOF(UnkObject_801E5614, 0x1744);

/* Two words that the copy assignment of UnkObject_801E55E0 copies as a pair (placeholder name;
 * meaning unknown). */
struct UnkPair_801E52F0 {
    /* 0x0 */ s32 field_0x0;
    /* 0x4 */ s32 field_0x4;
};
CHECK_SIZEOF(UnkPair_801E52F0, 0x8);

/* The 0x18 bytes at 0x18 of UnkObject_801E55E0, which its copy assignment copies as one block
 * (placeholder name). UnkObject_800BB74C::fn_801E51E4 fills the first 0xD bytes of an object that
 * it clears from lbl_8057D6A0: the two language words at 0x58, the sound mode word at 0x78 and the
 * byte at 0x7C. */
struct UnkRecord_801E51E4 {
    /* 0x00 */ s32 field_0x0;
    /* 0x04 */ s32 field_0x4;
    /* 0x08 */ s32 field_0x8;
    /* bool inferred: UnkObject_8035A408::fn_80359BC8 passes it to fn_80305AF0's bool parameter
     * without normalising it (USA 0x80359C04). */
    /* 0x0C */ bool field_0xC;
    /* 0x0D */ u8 field_0xD[0x10 - 0xD];
    /* Updated from lbl_8057D6A0.field_0x88.field_0x4 on stage goal (offset 0x28 of
     * UnkObject_800BB74C). */
    /* 0x10 */ u32 field_0x10;
    /* 0x14 */ u8 field_0x14[0x18 - 0x14];
};
CHECK_SIZEOF(UnkRecord_801E51E4, 0x18);

/* One of the two 0x1F5C-byte halves of UnkObject_800BB74C (placeholder name after its
 * constructor at 0x801E55E0 in the USA release; the original class is unknown). The generated
 * copy assignment is at 0x801E52F0. */
struct UnkObject_801E55E0 {
    /* Constructs field_0x30; the body is empty (0x801E55E0). */
    UnkObject_801E55E0();

    /* 0x0000 */ UnkPair_801E52F0 field_0x0;
    /* 0x0008 */ UnkPair_801E52F0 field_0x8;
    /* 0x0010 */ UnkPair_801E52F0 field_0x10;
    /* 0x0018 */ UnkRecord_801E51E4 field_0x18;
    /* 0x0030 */ UnkObject_801E5614 field_0x30;
    /* TMemoryCardCtrl stores fn_80051374's value here before it writes the save file and compares
     * the stored and the loaded values unsigned (meaning unknown). */
    /* 0x1774 */ u32 field_0x1774;
    /* Copied as one block by the copy assignment (contents unknown). */
    /* 0x1778 */ u8 field_0x1778[0x1F54 - 0x1778];
    /* 0x1F54 */ UnkPair_801E52F0 field_0x1F54;
};
CHECK_SIZEOF(UnkObject_801E55E0, 0x1F5C);

/* The 0x3EB8-byte static object (at 0x80576958 in the USA release) that fn_800BB74C constructs and
 * caches on first use (placeholder name; the original class is unknown). */
class UnkObject_800BB74C {
  public:
    /* Constructs both halves and calls fn_801E51E4 with a null source (0x801E559C in the USA
     * release). */
    UnkObject_800BB74C();

    /* Copies 0x1F5C bytes from source to field_0x0, or, when source is null, clears field_0x0 and
     * sets the first record number to 5 and field_0x18 from lbl_8057D6A0. In both cases it then
     * resets the parts' field_0x4 and time and the five key words of every record of field_0x0,
     * and copies field_0x0 to field_0x1F5C. The parameter type is inferred from the size; the only
     * known caller is the constructor. A non-null source must have 0x1F5C readable bytes that do
     * not overlap field_0x0 (the copy is a plain byte copy). */
    void fn_801E51E4(const UnkObject_801E55E0 *source);

    /* 0x0000 */ UnkObject_801E55E0 field_0x0;
    /* 0x1F5C */ UnkObject_801E55E0 field_0x1F5C;
};
CHECK_SIZEOF(UnkObject_800BB74C, 0x3EB8);

/* The pointer that fn_800BB74C caches (placeholder name; 0x805EE014 in the USA release). */
extern UnkObject_800BB74C *lbl_805EE014;

extern "C" {
/* Returns the object, constructing it on first use. */
UnkObject_800BB74C *fn_800BB74C(void);
/* For each of the 78 name and number pairs at USA 0x804D2470 whose name equals name, sets the bit
 * of the pair's number in field_0x0.field_0x30.field_0x16E4 of the object (the purpose and the
 * void return are inferred). The names in the table are BGM (.adx) and movie (.sfd) file names;
 * the audio manager's fn_801D524C passes it the BGM file name it also gives fn_801D7F2C. Requires
 * a live object and a NUL-terminated name (compared with strcmp). */
void fn_801E4F70(UnkObject_800BB74C *object, const char *name);
/* The BGM file name of number index, or null when index is 55 or more or fn_801E4F70 has not set
 * the number's bit. */
const char *fn_801E4FE0(UnkObject_800BB74C *object, u32 index);
/* The number of BGM file names (55). object is not read; each caller passes fn_800BB74C()'s
 * object, as for fn_801E4F70 and fn_801E4FE0 (parameter inferred from the callers). */
int fn_801E5038(UnkObject_800BB74C *object);
/* The first of the 326 rows of the row table (USA 0x804D1690) whose seven entries all select, in
 * the seven tables at USA 0x8053D9B0, a record number that is among the object's used record
 * numbers; -1 when there is none. Record number 0x27 only counts for entry value 4 when
 * field_0x68 is 3 and for entry value 5 when field_0x68 is 5. Requires a live object whose
 * used-record index (field_0x30.field_0x0) is at most 0x17, as for that member. */
int fn_801E5040(UnkObject_800BB74C *object);
/* The record number at index index of record number table table (USA 0x8053D9B0). Neither is range
 * checked: valid tables are 0 to 6 and valid indices 0 to 9. */
int fn_801E5140(int table, int index);
/* Copies the seven entries of row row of the row table to entries and returns whether the row's
 * bit is set in field_0x0.field_0x30.field_0x16A0; returns false without storing when row is not
 * in 0 to 325. For rows 0 to 325 it requires a live object and room for seven entries. */
bool fn_801E515C(UnkObject_800BB74C *object, s8 *entries, int row);
/* Tests bit in a 256-bit UnkBits_801E57B8 bitset without bounds checking (requires bits non-null
 * and bit < 256; behavior from body). */
bool fn_80174424(const UnkBits_801E57B8 *bits, u32 bit);
/* Sets bit in a 256-bit UnkBits_801E57B8 bitset without bounds checking (requires bits non-null
 * and bit < 256; behavior from body). */
void fn_80174448(UnkBits_801E57B8 *bits, u32 bit);
}

#endif
