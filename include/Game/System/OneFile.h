#ifndef GAME_SYSTEM_ONEFILE_H
#define GAME_SYSTEM_ONEFILE_H

#include <cstdint>
#include <dolphin/types.h>
#include "Game/System/ExpandBG.h"
#include "layout_check.h"
#include "rw/rwcore.h"

class Task;
struct RpClump;
struct RpDMorphAnimation;
struct RpWorld;
struct RtDict;
namespace Sonicteam {
namespace System {
class IHeap;
}
} // namespace Sonicteam

/* The game keeps most of its files in ".one" archives. An archive is a single chunk that holds a
 * OneFileHeader with the entries and behind it the contents of the files. All its words are
 * little-endian. The names of the two records and of their members are inferred. */

/* The entry of a file. */
struct OneFileEntry {
    /* 0x00 */ char name[0x2C]; /* in capital letters */
    /* The size of the contents before they were compressed. Signed: for OpenData's memcpy the PS2
     * release (SLUS-21261) loads it before the address (0x46F6A8 and 0x46F70C), and it would load
     * an unsigned one after it. */
    /* 0x2C */ int size;
    /* Where the contents start, counted from the OneFileHeader. The game replaces the offset with
     * the address. Portable builds keep it, because an address can be wider than this word. */
    /* 0x30 */ std::uint32_t offset;
    /* 0x34 */ std::uint32_t flags; /* bit 0: the contents are compressed */
};
CHECK_SIZEOF(OneFileEntry, 0x38);

/* The start of an archive. The game never uses the first two entries, which are empty in its
 * archives, and entryCount does not count them. */
struct OneFileHeader {
    /* 0x00 */ char version[0x10]; /* such as "One Ver 0.60" */
    /* 0x10 */ int entryCount;
    /* 0x14 */ u8 field_0x14[0x20]; /* nothing reads it */
    /* 0x34 */ OneFileEntry entries[1];
};
CHECK_OFFSETOF(OneFileHeader, entries, 0x34);

/* Receives what one of TOneFile's OneFileLoad functions has loaded, or null when the file could not
 * be read, and the user pointer that was passed to it (type name inferred). */
typedef void (*OneFileCallback)(void *data, void *user);

/* The number of tasks that are loading files with a callback, from all archives. The end of a stage
 * waits until there are none (USA (GUPE8P) 0x805EE194; defined in OneFile.cpp). */
extern int g_oneFileLoadCount;

/* An archive in memory. The North American Xbox release names the class in a message of
 * ResourceOneFile::Read (0x4F100); it has no RTTI. An unstripped PS2 binary of Sonic Heroes has a
 * class ONEFILE for such archives, and the functions that do the same work there have their names
 * from it: LoadOneFile, ReleaseOneFile, Exist, SetOneFile, CheckFileID, OpenData and those that
 * begin with OneFileLoad, except OneFileLoadData. All other names are inferred. */
class TOneFile {
  public:
    /* The index of an archive's first file: the functions count the files with the entries of the
     * header, whose first two are empty (names inferred). */
    enum FileIndex { FIRST_FILE = 2 };

    /* Takes the memory for archives from heap, or from AllocateMemory when heap is null, and loads
     * the archive called name when name is not null. */
    TOneFile(const char *name, Sonicteam::System::IHeap *heap);
    /* Releases the archive. */
    ~TOneFile();

    /* Loads the archive called name, unless it is the one that is loaded, and returns whether it is
     * loaded now. With a null name it only returns whether an archive is loaded. It returns false
     * while LoadOneFileAsync reads a file. */
    bool LoadOneFile(const char *name);
    /* Releases the archive and queues a request to read the one called name, into buffer or, when
     * buffer is null, into memory that the reader allocates. size is the size of buffer; nothing
     * checks that the file fits. SetOneFile takes the file once it is read, and callback, when it
     * is not null, is called with user. Returns whether the request was queued; while the read of
     * another file is in progress it is not. */
    bool LoadOneFileAsync(const char *name, void (*callback)(void *user), void *user, void *buffer,
                          u32 size);
    /* Frees the archive's memory. Returns false when no archive was loaded. */
    bool ReleaseOneFile();
    /* Whether an archive is loaded. */
    bool Exist() const;
    /* Releases the archive and takes the one of size bytes in buffer, which ReleaseOneFile will
     * free. Returns true. */
    bool SetOneFile(void *buffer, u32 size);

    /* Returns the entry at index, or null when no archive is loaded or index is not that of a
     * file. */
    OneFileEntry *GetEntry(int index) const;
    /* Returns the index of the file called name, whose letters can be small, or -1 when there is
     * none. */
    int CheckFileID(const char *name) const;
    /* Returns the index of the first file from start on whose name contains substring, or -1 when
     * there is none. start has to be the index of a file. */
    int SearchFileID(const char *substring, int start) const;

    /* Writes the contents of a file to buffer and returns their size, or 0 when there is no such
     * file. When callback is not null, it is called with the size and user during a later update,
     * and compressed contents are expanded by a thread; the function returns 0 for them. index has
     * the type of GetEntry's: TOneFileAsync passes its index to both without a conversion, which
     * the order of the loads shows in the PS2 release (SLUS-21261, 0x47026C and 0x470308). */
    u32 OpenData(int index, void *buffer, ExpandCallback callback, void *user) const;

    /* Load a file and return its contents, or what RenderWare reads from them. When callback is not
     * null, a task loads the file and passes the result to callback; the functions return null
     * then. The caller has to free the result. The missing "r" is in the original name. */
    void *OneFileLoadData(unsigned int index, OneFileCallback callback, void *user);
    RwTexDictionary *OneFileLoadTextureDictionay(unsigned int index, OneFileCallback callback,
                                                 void *user);
    RpClump *OneFileLoadClump(unsigned int index, OneFileCallback callback, void *user);
    RtDict *OneFileLoadUVAnim(unsigned int index, OneFileCallback callback, void *user);
    RpWorld *OneFileLoadWorld(unsigned int index, OneFileCallback callback, void *user);
    RpDMorphAnimation *OneFileLoadDeltaMorph(unsigned int index, OneFileCallback callback,
                                             void *user);

    /* Loads the clump in the file called name and returns it, or returns null when there is no such
     * file.
     * Matching workaround: an inferred inline member (name inferred), of which no copy is known.
     * DebugDisp's LoadModels (USA (GUPE8P) 0x802E0F60) does this five times. It stays a call in the
     * constructor of its own file (0x802E1524), which the compiler does only to a function that
     * contains a call that could be expanded as well. Revisit when a release with a copy turns
     * up. */
    RpClump *LoadClump(const char *name);

    /* The archive's header, for the readers outside this class's file.
     * Matching workaround: the accessor and its name are inferred; no release has a copy. The stage
     * manager's StageDataCallback keeps the header in r27 (USA (GUPE8P) 0x801775E4), and with a
     * direct read of m_header the compiler keeps it in r26. Revisit if a copy is found or a direct
     * read gives r27. */
    OneFileHeader *GetHeader() const {
        return m_header;
    }

    /* Count a task that loads a file of this archive, and count it out again (names inferred). The
     * PS2 release (SLUS-21261) has copies at 0x46E390 and 0x46E190. */
    void BeginLoad() {
        m_loadCount++;
        g_oneFileLoadCount++;
    }
    void EndLoad() {
        m_loadCount--;
        g_oneFileLoadCount--;
    }

    /* Returns size bytes for an archive from the heap, or null when there is no memory for them.
     * LoadOneFile has it expanded in the GameCube releases; the North American Xbox release has it
     * at 0x1EF10 (name inferred). */
    void *AllocateBuffer(u32 size);

    /* The name of the archive that LoadOneFile has loaded, otherwise empty. */
    /* 0x00 */ char m_name[0x2C];
    /* The file that SetOneFile has taken, with the chunk header, otherwise null. */
    /* 0x2C */ RwMemory m_file;
    /* 0x34 */ OneFileHeader *m_header;
    /* The chunk's data, which is in m_file or in memory that LoadOneFile has allocated. */
    /* 0x38 */ RwMemory m_data;
    /* 0x40 */ Sonicteam::System::IHeap *m_heap;
    /* 0x44 */ bool m_loading; /* whether LoadOneFileAsync's request is still queued or read */
    /* 0x48 */ void (*m_callback)(void *user);
    /* 0x4C */ void *m_user;
    /* 0x50 */ u8 field_0x50;   /* the constructor clears it and nothing reads it */
    /* 0x54 */ int m_loadCount; /* the tasks that are loading files with a callback */
};
CHECK_SIZEOF(TOneFile, 0x58);

inline RpClump *TOneFile::LoadClump(const char *name) {
    int index = CheckFileID(name);
    return index != -1 ? OneFileLoadClump(index, 0, 0) : 0;
}

/* The parent of the tasks that load files, which InitializeGame sets (USA (GUPE8P) 0x805EE190;
 * defined in OneFile.cpp). */
extern Task *g_oneFileTaskParent;
/* Matching workaround: an inferred inline function (name inferred). InitializeGame passes it a task
 * root, and the PS2 release (SLUS-21261) calls TaskManager::Instance() for this argument (0x2CCD4C,
 * see Singleton.h). Revisit when a release with a copy turns up. */
inline void SetOneFileTaskParent(Task *parent) {
    g_oneFileTaskParent = parent;
}

#endif
