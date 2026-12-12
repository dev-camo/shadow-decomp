#ifndef GAME_UNKFILE_8004CFB0_H
#define GAME_UNKFILE_8004CFB0_H

#include <dolphin/types.h>
#include "layout_check.h"

struct RpClump;

/* A 0x58-byte file object that holds a ".one" archive (placeholder name, after its constructor;
 * no RTTI). Only the members the constructor touches are mapped. fn_8004CA28 and fn_8004C358
 * (Game/UnkArchive_8004CA28.h) take the same object: ResourceOneFile constructs one (USA (GUPE8P)
 * 0x80014A60) and passes it to its loader, which calls both. The word at 0x34 points to the
 * archive's header (the loader reads the pointer at 0x80013C4C), whose word at 0x10 is the number
 * of entries (read at 0x80013C64). */
class UnkFile_8004CFB0 {
  public:
    /* Clears selected fields: the first byte of the name at 0x0, the eight bytes at 0x2C and the
     * eight at 0x38, the words at 0x34 and 0x54 and the bytes at 0x44 and 0x50. It stores mode at
     * 0x40 and, when name is not null, opens the file (fn_8004CDF4); with a null name, bytes 0x1 to
     * 0x2B stay uninitialized (behaviour from its body, 0x8004CFB0 in USA). The parameter names
     * are inferred; the known callers pass 0 as mode. */
    UnkFile_8004CFB0(const char *name, int mode);
    /* Releases the file (fn_8004CB20). */
    ~UnkFile_8004CFB0();

    /* The constructor clears the first byte; fn_8004C910 treats the file as loaded when this
     * string is not empty or 0x2C is not null (inferred). */
    /* 0x00 */ char field_0x0[0x2C];
    /* 0x2C */ u8 field_0x2C[0x40 - 0x2C];
    /* 0x40 */ int field_0x40;
    /* 0x44 */ u8 field_0x44[0x58 - 0x44];
};
CHECK_SIZEOF(UnkFile_8004CFB0, 0x58);

extern "C" {
/* Returns the index of the entry called name in file, or -1 when the file is not loaded, name is
 * null or no entry has that name (behaviour inferred from its body). */
int fn_8004C910(UnkFile_8004CFB0 *file, const char *name);
/* Creates the clump stored in entry index of file and returns it (behaviour inferred). callback
 * and data go to the loader object it creates (fn_8004BE94); with a callback it returns null
 * (inferred). The callback's signature is unknown: every caller in this file passes null. */
RpClump *fn_8004BB24(UnkFile_8004CFB0 *file, int index, void *callback, void *data);
}

#endif
