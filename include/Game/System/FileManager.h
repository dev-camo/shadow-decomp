#ifndef GAME_SYSTEM_FILEMANAGER_H
#define GAME_SYSTEM_FILEMANAGER_H

#include "Game/System/Singleton.h"
#include <dolphin/types.h>
#include "layout_check.h"

class Task;
struct DirectoryEntry;
struct FileRequest;
struct RtFile;
struct RwStream;

/* The queue that a request for LoadAsync waits in: the reader takes the requests of the first queue
 * first, and those of the last one when the other two are empty. The PS2 release (SLUS-21261) keeps
 * the queue as one byte (0x466A18), so it is an enumeration. The names are inferred. Every request
 * of the game waits in the second queue. */
enum ReadPriority { READ_PRIORITY_HIGH, READ_PRIORITY_NORMAL, READ_PRIORITY_LOW };

/* The singleton that the game reads its files with. The class has no RTTI: its name and those of
 * its functions and members are inferred from the code. */
class FileManager : public Sonicteam::System::Singleton<FileManager> {
  public:
    /* Installs Exists as the existence check. It leaves m_parent unset; Init sets it. */
    FileManager();
    ~FileManager();

    /* Returns the size of the file at path (the low word of its 64-bit length), or 0 when it cannot
     * be opened. */
    u32 GetFileSize(const char *path);
    /* Whether a file exists at path; the constructor stores this function in m_exists. */
    static bool Exists(const char *path);
    /* Lists the DVD directory dirPath: allocates an array of entries, stores it in *outEntries and
     * returns the number of entries. When filter is not null, only names that contain it are
     * listed. When the directory cannot be opened, *outEntries is null and the result is 0. The
     * caller frees a non-null *outEntries with FreeMemory. At most s_maxDirEntries entries fit; the
     * code does not check the count. */
    int ReadDirectory(DirectoryEntry **outEntries, const char *dirPath, const char *filter);
    /* Opens a RenderWare stream that reads the file at path, in the form that RsPathnameCreate
     * gives it. */
    RwStream *OpenStream(const char *path);
    /* Whether the installed existence check finds a file at path. Matching workaround: HasFile and
     * SetExistenceCheck are inferred inline members (names inferred). The PS2 release (SLUS-21261)
     * calls Instance() where they are used (see Singleton.h), for example in CreateCsdOneShot
     * (0x661EB8), InitializeGadgetStageDataEnd (0x2E8DE8 and 0x2E8E54) and InitializeGame
     * (0x2CCD2C). Revisit when a release with a copy turns up. */
    bool HasFile(const char *path) const {
        return m_exists(path);
    }
    void SetExistenceCheck(bool (*exists)(const char *path)) {
        m_exists = exists;
    }
    /* Queues request for the background reader (TBGReadManager.h) when m_exists accepts its
     * path. Returns whether it was queued; the queue keeps its own copy of the request and of the
     * path. */
    bool LoadAsync(FileRequest *request, ReadPriority queue);
    /* Reads the whole file at path into a buffer from AllocateMemory and returns it, or null when
     * the file cannot be opened. When size is not null it receives the number of bytes read; it is
     * left unchanged when the file cannot be opened. */
    void *Load(const char *path, u32 *size);
    /* Reads file into *buffer, allocating a buffer of the file's length first when *buffer is null,
     * and returns the number of bytes read. With a chunkSize other than 0 it reads in chunks of
     * that size and counts the last chunk rounded up to 32 bytes. bufferSize is not used. Returns 0
     * when file is null. */
    u32 Read(RtFile *file, void **buffer, u32 bufferSize, int chunkSize);
    /* Stores the parent task for the reader tasks and creates the TBGReadManager task. */
    void Init(Task *parent);

    /* 0x0 */ Task *m_parent; /* the parent of TBGReadManager and TFileControlAsycManager */
    /* The existence check that LoadAsync and the callers apply to a path before they read it:
     * Exists, from the constructor, until InitializeGame replaces it with the check against the
     * list of the files on the disc (FileExists in GameSystem.cpp). */
    /* 0x4 */ bool (*m_exists)(const char *path);

  private:
    /* The native copy contract is unknown, so copying and assignment are declared private and left
     * undefined. */
    FileManager(const FileManager &);
    FileManager &operator=(const FileManager &);
};
/* The static object is 8 bytes (0x805EE0C8-0x805EE0D0 in the USA release). */
CHECK_SIZEOF(FileManager, 0x8);

/* A request for LoadAsync (the names of the record and its members are inferred). The queue entry
 * and the reading thread copy its six words. When data is null, the reader allocates a buffer of
 * the file's length rounded up to 32 bytes and stores its size in size; after the read, size holds
 * the number of bytes read. The callback runs on the task thread, after the file is closed, and
 * reads the file's data from data and the object from userData. The original leaves the word at
 * 0x14 unset; portable builds clear it. */
struct FileRequest {
    /* 0x00 */ const char *path;
    /* 0x04 */ void *data;
    /* 0x08 */ s32 size;
    /* 0x0C */ void *userData;
    /* 0x10 */ void (*callback)(FileRequest *request);
    /* 0x14 */ u32 field_0x14;
};
CHECK_SIZEOF(FileRequest, 0x18);

/* An entry of the array that ReadDirectory allocates (the names of the record and its members are
 * inferred): flags is 1 for a subdirectory, whose size is -1, and 2 for a file, whose size is its
 * length or -1 when it cannot be opened. */
struct DirectoryEntry {
    /* 0x000 */ char name[0x100];
    /* 0x100 */ s32 size;
    /* 0x104 */ u32 flags;
};
CHECK_SIZEOF(DirectoryEntry, 0x108);

#endif
