#ifndef GAME_UNKFILEMANAGER_800371D8_H
#define GAME_UNKFILEMANAGER_800371D8_H

#include <dolphin/types.h>
#include "layout_check.h"

/* The object that fn_800371D8 returns (placeholder class name; the original class is unknown): a
 * static object (at 0x805EE0C8 in the USA release, GUPE8P) that the function constructs
 * (fn_80045290) on the first call, registering its destructor (fn_80045254), and caches in a
 * static pointer. Only the word at 0x4 is mapped. */
class UnkFileManager_800371D8 {
  public:
    /* fn_80045290 (installs the function at 0x4, the store at 0x80045298 in the USA release) and
     * fn_80045254; fn_800371D8 constructs the static object and registers the destructor. */
    UnkFileManager_800371D8();
    ~UnkFileManager_800371D8();

    /* 0x0 */ u8 field_0x0[0x4];
    /* The constructor stores fn_80044E80 here, which returns whether fn_8047A67C returns non-zero
     * for the path (the parameter and result types are inferred). TGiPause calls it with the copy
     * that fn_80051810 makes of a texture dictionary's path before it reads the file. */
    /* 0x4 */ bool (*field_0x4)(const char *path);

  private:
    /* The native copy contract is unknown, so copying and assignment are declared private and
     * left undefined. */
    UnkFileManager_800371D8(const UnkFileManager_800371D8 &);
    UnkFileManager_800371D8 &operator=(const UnkFileManager_800371D8 &);
};
/* The static object is 8 bytes (0x805EE0C8-0x805EE0D0 in the USA release). */
CHECK_SIZEOF(UnkFileManager_800371D8, 0x8);

/* A request for fn_80045044 (placeholder name; member names inferred). fn_800454F8, which
 * fn_80045044 calls, copies its six words into a queue entry (USA (GUPE8P) 0x80045574-0x800455A4).
 * The fog loader in Game/fn_8016A108.cpp sets path, userData and callback and clears the words at
 * 0x4 and 0x8. The original leaves the word at 0x14 unset. Portable builds clear it. The callback
 * reads the file's data from data and the object from userData. */
struct UnkFileRequest_80045044 {
    /* 0x00 */ const char *path;
    /* 0x04 */ void *data;
    /* 0x08 */ u32 field_0x8;
    /* 0x0C */ void *userData;
    /* 0x10 */ void (*callback)(UnkFileRequest_80045044 *request);
    /* 0x14 */ u32 field_0x14;
};
CHECK_SIZEOF(UnkFileRequest_80045044, 0x18);

/* Directory entry record populated by fn_80044EAC (placeholder name; member names inferred).
 * fn_80044EAC allocates an array of these records via fn_80049B90 (caller frees with fn_80049B34),
 * copying each DVDDirEntry name into name, setting flags to 1 (size -1) for subdirectories or 2
 * for regular files. */
struct UnkDirEntry_80044EAC {
    /* 0x000 */ char name[0x100];
    /* 0x100 */ s32 size;
    /* 0x104 */ u32 flags;
};
CHECK_SIZEOF(UnkDirEntry_80044EAC, 0x108);

/* The names, the parameter types and the const qualifiers are not known (inferred); the
 * behaviour comes from the bodies. */
/* The pointer fn_800371D8 caches (placeholder name; defined with the data of an earlier file, USA
 * (GUPE8P) 0x805EDFC4). */
extern UnkFileManager_800371D8 *lbl_805EDFC4;

extern "C" {
UnkFileManager_800371D8 *fn_800371D8(void);
/* Enumerates DVD directory dirPath (optionally filtering names by strstr(name, filter) when
 * filter is non-null), allocating an array of UnkDirEntry_80044EAC records with fn_80049B90,
 * storing the array pointer in *outEntries (or null on DVDOpenDir failure), and returning the
 * entry count. Caller releases a non-null *outEntries with fn_80049B34. Does not read manager. */
int fn_80044EAC(UnkFileManager_800371D8 *manager, UnkDirEntry_80044EAC **outEntries,
                const char *dirPath, const char *filter);
/* Opens the file at path with fn_800513E0 (mode "rb"), reads it into a buffer allocated with
 * fn_80049B90 and returns the buffer; when size is not null it also stores the file's size (the
 * word at 0x4 of the file record) times the count that fn_8047A3E0 returns in *size. It returns
 * null and leaves *size unchanged when fn_800513E0 returns null. It does not read manager. */
void *fn_8004509C(UnkFileManager_800371D8 *manager, const char *path, u32 *size);
/* Calls the function pointer at 0x10C of the object that lbl_805F15B4 points to with data (the
 * void return is inferred). */
void fn_80049B34(void *data);
/* Calls the function pointer at 0x108 of the same object with size and kind + 0x32 and returns
 * its result; callers use the result as storage of size bytes and release it with fn_80049B34
 * (the parameter names and types are inferred). */
void *fn_80049B90(u32 size, int kind);
/* Zero-initialized allocation from the game's kind-tagged allocator (freed via fn_80049B34). */
void *fn_80049B60(unsigned long count, unsigned long size, int kind);
/* Calls the function pointer at 0x4 of manager with the request's path and, only when it returns
 * true, returns fn_800454F8's result for the request and arg2; returns false otherwise. The fog
 * loader in Game/fn_8016A108.cpp passes 1 as arg2. */
bool fn_80045044(UnkFileManager_800371D8 *manager, UnkFileRequest_80045044 *request, int arg2);
/* Reverses the byte order of each 32-bit word in the size bytes at data (size rounded up to whole
 * words; nothing when size is not positive). */
void fn_80043D0C(void *data, int size);
}

#endif
