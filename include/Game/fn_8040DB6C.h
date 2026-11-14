#ifndef GAME_FN_8040DB6C_H
#define GAME_FN_8040DB6C_H

#include "layout_check.h"

/* One 44-byte element of the array that fn_8040DB6C indexes (placeholder name). Recovered view:
 * only the members that the camera mode's update at USA (GUPE8P) 0x80008E2C reads are mapped. It
 * tests bits of the first word and reads the four floats, which it uses as two pairs of signed
 * amounts; what the array holds is not established. */
typedef struct Fn8040DB6CEntry {
    /* 0x00 */ unsigned int flags;
    /* 0x04 */ char field_0x4[0xC];
    /* 0x10 */ float field_0x10;
    /* 0x14 */ float field_0x14;
    /* 0x18 */ char field_0x18[0x4];
    /* 0x1C */ float field_0x1C;
    /* 0x20 */ float field_0x20;
    /* 0x24 */ char field_0x24[0x8];
} Fn8040DB6CEntry;
CHECK_SIZEOF(Fn8040DB6CEntry, 0x2C);

#ifdef __cplusplus
extern "C" {
#endif
/* Returns &base[index]. */
Fn8040DB6CEntry *fn_8040DB6C(Fn8040DB6CEntry *base, unsigned int index);
#ifdef __cplusplus
}

/* The object that holds the array (placeholder name after its constructor). The constructor
 * (0x8040DC5C) constructs the four elements with fn_8040DCB0 and clears the words at 0xB0 and
 * 0xB4; the destructor (0x8040DB80) deletes the object at 0xB4 through its vtable when it is not
 * null and destroys the elements with fn_8040DC20. Its one instance is constructed on first use
 * by fn_80009208. Recovered view: only the elements are mapped (name inferred). The size is the
 * 0xBC bytes before the next file's .bss in every region (the last word may be alignment padding:
 * no code found accesses 0xB8). */
class UnkEntryArray_8040DC5C {
  public:
    UnkEntryArray_8040DC5C();
    ~UnkEntryArray_8040DC5C();

    /* 0x00 */ Fn8040DB6CEntry m_entries[4];
    /* 0xB0 */ unsigned char field_0xB0[0xBC - 0xB0];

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
#endif

#endif
