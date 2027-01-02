#ifndef GAME_SET_SETFILEFORMAT_H
#define GAME_SET_SETFILEFORMAT_H

#include <dolphin/types.h>
#include "layout_check.h"

/* The files that describe a stage's set objects: the set files (stg%04d/stg%04d_*.dat) and
 * setid.bin. Both are little-endian. The functions below swap their headers and the entries of
 * setid.bin; SetDataControl::Load swaps a set file's records and parameter words itself. */

/* The header of a set file (name inferred). recordCount records (SetAdapterRecord) follow it
 * directly, then parameterSize bytes of parameter words; SetDataControl::Load copies both into the
 * object's arrays, which hold at most ADAPTER_COUNT records. SwapSetFileHeader swaps the header
 * with the format "ccccii". The records are copied as raw bytes, so their layout (including the
 * 32-bit parameters pointer, which the loader replaces) assumes the target's 32-bit pointers. */
struct SetFileHeader {
    /* g_setFileMagic */
    /* 0x0 */ char magic[4];
    /* 0x4 */ u32 recordCount;
    /* 0x8 */ u32 parameterSize;
};
CHECK_SIZEOF(SetFileHeader, 0xC);

/* One entry of setid.bin (name inferred): a gadget kind and the stages that use it, one bit for
 * each Stage::Id (bit 31 of the first word is Stage::Practice). SwapSetIdEntry swaps it. */
struct SetIdEntry {
    /* Compared with GadgetTypeInfo::id. */
    /* 0x0 */ u32 kind;
    /* 0x4 */ u32 stageMask[2];
};
CHECK_SIZEOF(SetIdEntry, 0xC);

/* The header of setid.bin (name inferred); count entries follow it. SwapSetIdHeader swaps
 * count. */
struct SetIdHeader {
    /* 0x0 */ u32 field_0x0;
    /* 0x4 */ s32 count;
};
CHECK_SIZEOF(SetIdHeader, 0x8);

/* The tag at the start of a set file, "sky2" (name inferred). */
extern const char *const g_setFileMagic;

/* Swap the byte order of a setid.bin entry, of the count in setid.bin's header and of a set file's
 * header (names inferred). The PS2 releases swap nothing (see Endian.h). */
#ifdef PLATFORM_PS2
inline void SwapSetIdHeader(SetIdHeader *header) {}
inline void SwapSetFileHeader(SetFileHeader *header) {}
#else
void SwapSetIdEntry(SetIdEntry *entry);
void SwapSetIdHeader(SetIdHeader *header);
void SwapSetFileHeader(SetFileHeader *header);
#endif

#endif
