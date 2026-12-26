#ifndef GAME_UNKTABLE_8040E61C_H
#define GAME_UNKTABLE_8040E61C_H

#include <dolphin/types.h>
#include "layout_check.h"

/* Inferred from the eight-byte stride and the two offsets read by Find. */
struct UnkTableName_8040E61C {
    unsigned int dataOffset;
    unsigned int nameOffset;
};
CHECK_SIZEOF(UnkTableName_8040E61C, 0x8);

/* The file constructor borrows a writable, word-aligned buffer and fixes up its data
 * in place. Pass a complete, valid file only once. Its storage must outlive the table
 * and every pointer returned by the lookup. Relocated addresses must fit in 32 bits.
 * Class and member names are inferred. */
class UnkTable_8040E61C {
  public:
    UnkTable_8040E61C(void *data);
    ~UnkTable_8040E61C();

    /* Looks name up in the name list and returns a pointer into the data, or null when it is not
     * found (name and behaviour inferred; confirmed member function in the North American Xbox
     * release at 0x30EB10). */
    void *Find(const char *name) const;

    /* 0x00 */ u8 field_0x0; // Set when the table owns the arrays (inferred); the constructor
                             // from a file clears it.
    /* 0x01 */ bool nativeOrder;
    /* 0x04 */ unsigned int dataSize;
    /* 0x08 */ unsigned int relocationSize;
    /* 0x0C */ unsigned int nameCount;
    /* 0x10 */ unsigned int field_0x10;
    /* 0x14 */ void *field_0x14; // Payload type depends on the file.
    /* 0x18 */ unsigned char *relocations;
    /* 0x1C */ UnkTableName_8040E61C *names;
    /* 0x20 */ unsigned char *field_0x20; // Eight bytes per entry, contents unknown.
    /* 0x24 */ char *strings;

  private:
    /* Copying has not been recovered, and a member-wise copy of an owning table would free its
     * arrays twice (declared only, as in C++03). */
    UnkTable_8040E61C(const UnkTable_8040E61C &);
    UnkTable_8040E61C &operator=(const UnkTable_8040E61C &);
};
CHECK_SIZEOF(UnkTable_8040E61C, 0x28);
CHECK_OFFSETOF(UnkTable_8040E61C, field_0x0, 0x0);
CHECK_OFFSETOF(UnkTable_8040E61C, field_0x14, 0x14);
CHECK_OFFSETOF(UnkTable_8040E61C, relocations, 0x18);
CHECK_OFFSETOF(UnkTable_8040E61C, names, 0x1C);
CHECK_OFFSETOF(UnkTable_8040E61C, field_0x20, 0x20);
CHECK_OFFSETOF(UnkTable_8040E61C, strings, 0x24);

#endif
