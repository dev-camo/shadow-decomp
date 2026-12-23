#ifndef GAME_FN_800CB304_H
#define GAME_FN_800CB304_H

#include <dolphin/types.h>
#include "layout_check.h"

/* The files that describe a stage's set objects: the set files (stg%04d/stg%04d_*.dat) and
 * setid.bin. Both are little-endian. The functions below swap their headers and the entries of
 * setid.bin; SetDataControl::Load swaps a set file's records and parameter words itself. */

/* The header of a set file (placeholder name). recordCount records (UnkOwnerRecord_800C9D24)
 * follow it directly, then parameterSize bytes of parameter words; SetDataControl::Load copies both
 * into the object's arrays, which hold at most OWNER_COUNT records. fn_800CB368 swaps the header
 * with the format "ccccii". The records are copied as raw bytes, so their layout (including the
 * 32-bit parameters pointer, which the loader replaces) assumes the target's 32-bit pointers. */
struct UnkSetFileHeader_800CB368 {
    /* g_setFileMagic */
    /* 0x0 */ char magic[4];
    /* 0x4 */ u32 recordCount;
    /* 0x8 */ u32 parameterSize;
};
CHECK_SIZEOF(UnkSetFileHeader_800CB368, 0xC);

/* One entry of setid.bin (placeholder name): a gadget kind and the stages that use it, one bit
 * per stage index (bit 31 of the first word is stage 0). fn_800CB304 swaps it. */
struct UnkSetIdEntry_800CB304 {
    /* Compared with GadgetTypeInfo::id. */
    /* 0x0 */ u32 kind;
    /* 0x4 */ u32 stageMask[2];
};
CHECK_SIZEOF(UnkSetIdEntry_800CB304, 0xC);

/* The header of setid.bin (placeholder name); count entries follow it. fn_800CB340 swaps count. */
struct UnkSetIdHeader_800CB340 {
    /* 0x0 */ u32 field_0x0;
    /* 0x4 */ s32 count;
};
CHECK_SIZEOF(UnkSetIdHeader_800CB340, 0x8);

/* The tag at the start of a set file, "sky2" (name inferred). */
extern const char *const g_setFileMagic;

extern "C" {
/* Swap the byte order of a setid.bin entry, of the count in setid.bin's header and of a set
 * file's header. */
void fn_800CB304(UnkSetIdEntry_800CB304 *entry);
void fn_800CB340(UnkSetIdHeader_800CB340 *header);
void fn_800CB368(UnkSetFileHeader_800CB368 *header);
}

#endif
