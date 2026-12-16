#ifndef GAME_UNKFILEMANAGER_800371D8_H
#define GAME_UNKFILEMANAGER_800371D8_H

#include <dolphin/types.h>
#include "layout_check.h"

class Task;
struct RtFile;
struct RwStream;
struct UnkDirEntry_80044EAC;
struct UnkFileRequest_80045044;

/* The object that fn_800371D8 returns (placeholder class name; the original class has no RTTI): a
 * static object (at 0x805EE0C8 in the USA release, GUPE8P) that the function constructs on the
 * first call, registering its destructor, and caches in a static pointer. Its functions are in
 * Game/UnkFileManager_800371D8.cpp; their names and the member names are inferred from the code. */
class UnkFileManager_800371D8 {
  public:
    /* Installs Exists as the existence check. It leaves m_parent unset; Init sets it. */
    UnkFileManager_800371D8();
    ~UnkFileManager_800371D8();

    /* Returns the size of the file at path (the low word of its 64-bit length), or 0 when it
     * cannot be opened. */
    u32 GetFileSize(const char *path);
    /* Whether a file exists at path; the constructor stores this function in m_exists. */
    static bool Exists(const char *path);
    /* Lists the DVD directory dirPath: allocates an array of UnkDirEntry_80044EAC records with
     * fn_80049B90, stores it in *outEntries and returns the number of entries. When filter is not
     * null, only names that contain it are listed. When the directory cannot be opened,
     * *outEntries is null and the result is 0. The caller frees a non-null *outEntries with
     * fn_80049B34. At most s_maxDirEntries entries fit; the code does not check the count. */
    int ReadDirectory(UnkDirEntry_80044EAC **outEntries, const char *dirPath, const char *filter);
    /* Opens a RenderWare stream that reads the file at path, after fn_80051810 has made the
     * path's full form. */
    RwStream *OpenStream(const char *path);
    /* Queues request for the background reader in queue 0, 1 or 2 (0 is read first) when
     * m_exists accepts its path. Returns whether it was queued; the queue keeps its own copy of
     * the request and of the path. */
    bool LoadAsync(UnkFileRequest_80045044 *request, int queue);
    /* Reads the whole file at path into a buffer from fn_80049B90 and returns it, or null when the
     * file cannot be opened. When size is not null it receives the number of bytes read; it is
     * left unchanged when the file cannot be opened. */
    void *Load(const char *path, u32 *size);
    /* Reads file into *buffer, allocating a buffer of the file's length first when *buffer is
     * null, and returns the number of bytes read. With a chunkSize other than 0 it reads in chunks
     * of that size and counts the last chunk rounded up to 32 bytes. bufferSize is not used.
     * Returns 0 when file is null. */
    u32 Read(RtFile *file, void **buffer, u32 bufferSize, int chunkSize);
    /* Stores the parent task for the reader tasks and creates the TBGReadManager task. */
    void Init(Task *parent);

    /* 0x0 */ Task *m_parent; /* the parent of TBGReadManager and TFileControlAsycManager */
    /* The existence check that LoadAsync and the callers apply to a path before they read it
     * (Exists, from the constructor). */
    /* 0x4 */ bool (*m_exists)(const char *path);

  private:
    /* The native copy contract is unknown, so copying and assignment are declared private and
     * left undefined. */
    UnkFileManager_800371D8(const UnkFileManager_800371D8 &);
    UnkFileManager_800371D8 &operator=(const UnkFileManager_800371D8 &);
};
/* The static object is 8 bytes (0x805EE0C8-0x805EE0D0 in the USA release). */
CHECK_SIZEOF(UnkFileManager_800371D8, 0x8);

/* A request for LoadAsync (placeholder name; member names inferred). The queue entry and the
 * reading thread copy its six words. The fog loader in Game/fn_8016A108.cpp sets path, userData
 * and callback and clears the words at 0x4 and 0x8. The original leaves the word at 0x14 unset.
 * Portable builds clear it. When data is null, the reader allocates a buffer of the file's length
 * rounded up to 32 bytes and stores its size in the word at 0x8; after the read that word holds
 * the number of bytes read. The callback runs on the task thread, after the file is closed, and
 * reads the file's data from data and the object from userData. */
struct UnkFileRequest_80045044 {
    /* 0x00 */ const char *path;
    /* 0x04 */ void *data;
    /* 0x08 */ s32 field_0x8;
    /* 0x0C */ void *userData;
    /* 0x10 */ void (*callback)(UnkFileRequest_80045044 *request);
    /* 0x14 */ u32 field_0x14;
};
CHECK_SIZEOF(UnkFileRequest_80045044, 0x18);

/* Directory entry record that ReadDirectory fills (placeholder name; member names inferred):
 * flags is 1 for a subdirectory, whose size is -1, and 2 for a file, whose size is its length or
 * -1 when it cannot be opened. */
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
/* Wrappers of the setters in Game/fn_80051AB4.c (fn_80049AF4 calls fn_80051AB4; fn_80049B14 passes
 * value to fn_80051AC0). */
void fn_80049AF4(void);
void fn_80049B14(s32 value);
/* Calls the function pointer at 0x10C of the object that lbl_805F15B4 points to with data (the
 * void return is inferred). */
void fn_80049B34(void *data);
/* Calls the function pointer at 0x108 of the same object with size and kind + 0x32 and returns
 * its result; callers use the result as storage of size bytes and release it with fn_80049B34
 * (the parameter names and types are inferred). */
void *fn_80049B90(u32 size, int kind);
/* Zero-initialized allocation from the game's kind-tagged allocator (freed via fn_80049B34). */
void *fn_80049B60(unsigned long count, unsigned long size, int kind);
}

#endif
