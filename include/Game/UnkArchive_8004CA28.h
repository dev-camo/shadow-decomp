#ifndef GAME_UNKARCHIVE_8004CA28_H
#define GAME_UNKARCHIVE_8004CA28_H

#include <dolphin/types.h>
#include <cstdint>
#include <cstring>
#include "Game/TExpandBG.h"
#include "Game/UnkFile_8004CFB0.h"
#include "layout_check.h"

/* An entry of the archive (placeholder name). fn_8004CA28 steps over the entries in units of 0x38
 * bytes. Callers read a file name from the start of the entry, and TOneFileAsync<void>::Step sizes
 * the buffer it allocates for the entry from the word at 0x2C; the name's own length is not known,
 * 0x2C is only the room in front of that word. The three on-disc words are little-endian.
 * The game replaces the offset at 0x30 with an address. Portable builds keep the offset
 * because a pointer may be wider than the word. */
struct UnkArchiveEntry_8004CA28 {
    /* 0x00 */ char name[0x2C];
    /* 0x2C */ std::uint32_t field_0x2C;
    /* 0x30 */ std::uint32_t field_0x30;
    /* 0x34 */ std::uint32_t field_0x34;
};
CHECK_SIZEOF(UnkArchiveEntry_8004CA28, 0x38);

/* Pre-0.60 archive entry layout (placeholder name): in archives up to version 0.59, the three
 * metadata words sit at 0x20..0x2B and fn_8004CD10 shifts them in place to 0x2C..0x37. */
struct UnkArchiveEntryOld_8004CA28 {
    /* 0x00 */ char name[0x20];
    /* 0x20 */ std::uint32_t words[3];
};
CHECK_SIZEOF(UnkArchiveEntryOld_8004CA28, 0x2C);

/* The names, the parameter types and the const qualifiers are not known (inferred); the
 * behaviour comes from the bodies. */
extern "C" {
/* Returns entry index of the archive, or null when the archive has neither a non-zero word at
 * 0x2C nor a non-empty string at 0x0, when index is below 2, or when index is not below 2 plus
 * the count at 0x10 of the object that the archive's word at 0x34 points to. */
UnkArchiveEntry_8004CA28 *fn_8004CA28(const UnkFile_8004CFB0 *archive, int index);
/* Creates the 0x60-byte TOneFileAsync<void> task that loads entry index. With a callback it returns
 * null, and the task later passes its result pointer (null when the read failed) and user to
 * the callback. Without one it steps the task itself (TOneFileAsync<void>::Step) until the task
 * finishes and returns the result pointer. */
void *fn_8004C358(UnkFile_8004CFB0 *archive, int index, UnkArchiveCallback_8004C358 callback,
                  void *user);
/* Copies or decompresses entry index of archive into buffer and returns the byte count written
 * (0 when archive is not loaded, the entry is missing, or the read is queued with callback;
 * fn_80043FB8's result when bit 0 of the entry's word at 0x34 is set; otherwise the entry's word
 * at 0x2C) (behaviour from its body). */
u32 fn_8004C748(const UnkFile_8004CFB0 *archive, int index, void *buffer, ExpandCallback callback,
                void *user);
}

/* Whether name contains a '.' and the four characters from its first '.' equal the first four of
 * extension (the name, the const qualifiers and this header are inferred). The two files that are
 * compiled without inlining, Game/fn_80171B38.cpp and Game/fn_8022873C.cpp, call it (USA (GUPE8P)
 * 0x80171E74, Japan (GUPJ8P) 0x8017221C, PAL (GUPP8P) 0x80172258); all other users expand it. The
 * PS2 release (SLUS-21261) has its copy at 0x3DDF60, called from the same two files. */
inline bool HasExtension(const char *name, const char *extension) {
    const char *dot = strchr(name, '.');
    if (dot != NULL && strncmp(dot, extension, 4) == 0) {
        return true;
    }
    return false;
}

#endif
