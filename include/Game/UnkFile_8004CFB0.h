#ifndef GAME_UNKFILE_8004CFB0_H
#define GAME_UNKFILE_8004CFB0_H

#include <dolphin/types.h>
#include "layout_check.h"

class Task;
struct RpClump;
struct RpDMorphAnimation;
struct RpWorld;
struct RtDict;
struct RwTexDictionary;
namespace Sonicteam {
namespace System {
class IHeap;
}
} // namespace Sonicteam

/* The header of a loaded .one archive (placeholder name): the word at 0x10 is the number of
 * entries (fn_8004CA28 bounds the index with it). Only that word is mapped. */
struct UnkArchiveHeader_8004CFB0 {
    /* 0x00 */ u8 field_0x0[0x10];
    /* 0x10 */ int m_entryCount;
};
/* Checks only the mapped prefix. */
CHECK_SIZEOF(UnkArchiveHeader_8004CFB0, 0x14);

/* Buffer pointer + size pair inside UnkFile_8004CFB0 (placeholder name). */
struct UnkFileBuffer_8004CFB0 {
    /* 0x0 */ void *ptr;
    /* 0x4 */ u32 size;
};
CHECK_SIZEOF(UnkFileBuffer_8004CFB0, 0x8);

/* A 0x58-byte file object that holds a ".one" archive (placeholder name, after its constructor;
 * no RTTI; member names inferred from use). fn_8004CA28 and fn_8004C358
 * (Game/UnkArchive_8004CA28.h) take the same object: ResourceOneFile constructs one (USA (GUPE8P)
 * 0x80014A60) and passes it to its loader, which calls both. The word at 0x34 points to the
 * archive's header (the loader reads the pointer at 0x80013C4C), whose word at 0x10 is the number
 * of entries (read at 0x80013C64). */
class UnkFile_8004CFB0 {
  public:
    /* Clears selected fields: the first byte of the name at 0x0, the eight bytes at 0x2C and the
     * eight at 0x38, the words at 0x34 and 0x54 and the bytes at 0x44 and 0x50. It stores heap at
     * 0x40 and, when name is not null, opens the file (fn_8004CDF4); with a null name, bytes 0x1 to
     * 0x2B stay uninitialized (behaviour from its body, 0x8004CFB0 in USA). The parameter names
     * are inferred; the known callers pass a null heap. */
    UnkFile_8004CFB0(const char *name, Sonicteam::System::IHeap *heap);
    /* Releases the file (fn_8004CB20). */
    ~UnkFile_8004CFB0();
    /* Creates the clump stored in the entry called name and returns it, or returns null when there
     * is no such entry.
     * Matching workaround: an inferred inline member (name inferred), of which no copy is known.
     * DebugDisp's LoadModels (USA (GUPE8P) 0x802E0F60) does this five times. It stays a call in the
     * constructor of its own file (0x802E1524), which the compiler does only to a function that
     * contains a call that could be expanded as well. Revisit when a release with a
     * copy turns up. */
    RpClump *LoadClump(const char *name);

    /* The constructor clears the first byte; fn_8004C910 treats the file as loaded when this
     * string is not empty or m_asyncBuf.ptr is not null (inferred). */
    /* 0x00 */ char field_0x0[0x2C];
    /* 0x2C */ UnkFileBuffer_8004CFB0 m_asyncBuf;
    /* 0x34 */ UnkArchiveHeader_8004CFB0 *m_header;
    /* 0x38 */ UnkFileBuffer_8004CFB0 m_data;
    /* The heap the file's buffers go back to, or null for the default free (fn_80049B34). The
     * release function that the destructor calls (USA 0x8004CB20) passes each buffer to slot
     * 0x18 of its vtable, which is IHeap::Free (the type is inferred from that call). */
    /* 0x40 */ Sonicteam::System::IHeap *m_heap;
    /* 0x44 */ bool m_loading;
    /* 0x45 */ u8 field_0x45[3];
    /* 0x48 */ void (*m_callback)(void *);
    /* 0x4C */ void *m_user;
    /* 0x50 */ u8 field_0x50;
    /* 0x51 */ u8 field_0x51[3];
    /* The number of reads in progress (incremented per request, decremented on completion;
     * signed: the event scene code compares it with cmpwi). */
    /* 0x54 */ s32 field_0x54;
};
CHECK_SIZEOF(UnkFile_8004CFB0, 0x58);

/* The function that the loader tasks of fn_8004C358 (Game/UnkArchive_8004CA28.h), fn_8004BF40 and
 * fn_8004B2F0 call with their result pointer and the user pointer when they finish (name inferred;
 * the parameter types are inferred from the two words that the tasks pass). For fn_8004C358 the
 * result pointer is the loaded data, or null when the read failed: TOneFileAsync<void>::Step then
 * frees its buffer and still calls the function. */
typedef void (*UnkArchiveCallback_8004C358)(void *data, void *user);

extern "C" {
/* Returns the index of the entry matching an upper-case copy of name (converting 'a'..'z' and
 * copying at most 0x2C characters), or -1 when the file is not loaded, name is null or no entry
 * matches (behaviour inferred from its body). */
int fn_8004C910(const UnkFile_8004CFB0 *file, const char *name);
/* Creates the clump stored in entry index of file and returns it (behaviour inferred). callback
 * and data go to the TOneFileAsync<RpClump> task it creates; with a callback it returns null
 * (behaviour from its body). */
RpClump *fn_8004BB24(UnkFile_8004CFB0 *file, int index, UnkArchiveCallback_8004C358 callback,
                     void *data);
/* Return the texture dictionary (fn_8004BF40) or the RtDict (fn_8004B70C) stored in entry index of
 * file, like fn_8004BB24: with a callback they return null, otherwise they step the loader object
 * they create until it finishes (behaviour from their bodies). ResourceOneFile passes null for
 * both callback and data; the land manager passes a callback to fn_8004BF40. */
RwTexDictionary *fn_8004BF40(UnkFile_8004CFB0 *file, int index,
                             UnkArchiveCallback_8004C358 callback, void *data);
RtDict *fn_8004B70C(UnkFile_8004CFB0 *file, int index, UnkArchiveCallback_8004C358 callback,
                    void *data);
/* Returns the world stored in entry index of file in the same way (behaviour from its body). */
RpWorld *fn_8004B2F0(UnkFile_8004CFB0 *file, int index, UnkArchiveCallback_8004C358 callback,
                     void *data);
/* Returns the delta-morph animation stored in entry index of file in the same way (returns null
 * when callback is given; otherwise steps TOneFileAsync<RpDMorphAnimation>::Step until done;
 * behaviour from its body). */
RpDMorphAnimation *fn_8004ADB0(UnkFile_8004CFB0 *file, int index,
                               UnkArchiveCallback_8004C358 callback, void *data);
/* Returns the index of the first entry of file, from entry start on, whose name contains
 * substring; -1 when the file is not loaded, substring is null or no such entry comes before an
 * entry that fn_8004CA28 does not return (behaviour from its body). */
int fn_8004C850(const UnkFile_8004CFB0 *file, const char *substring, int start);
/* Returns whether file is loaded: m_asyncBuf.ptr is not null or field_0x0 is not empty
 * (behaviour from its body). */
bool fn_8004CAF8(const UnkFile_8004CFB0 *file);
/* Synchronously opens and parses the archive called name into file. Returns true once the archive
 * is loaded (including when the same name is already loaded or name is null and a file is loaded),
 * or false while an asynchronous read is pending, when name is null and no file is loaded, when
 * the stream does not open, or when allocation fails (behaviour from its body). */
bool fn_8004CDF4(UnkFile_8004CFB0 *file, const char *name);
/* Starts reading the archive called name into file: stores callback in m_callback and user in
 * m_user and queues the read (UnkFileManager_800371D8::LoadAsync) with an optional
 * caller-allocated buffer and size (null lets the reader allocate; the size is not checked against
 * the file). Returns true when the read was queued, false when m_loading is already set or the
 * queue refused it (behaviour from its body). */
bool fn_8004CC6C(UnkFile_8004CFB0 *file, const char *name, void (*callback)(void *), void *user,
                 void *buffer, u32 size);
}

inline RpClump *UnkFile_8004CFB0::LoadClump(const char *name) {
    int index = fn_8004C910(this, name);
    return index != -1 ? fn_8004BB24(this, index, 0, 0) : 0;
}

/* The task of layer 0, stored by GameSystem's fn_801E2234 and used as parent for TOneFileNotice
 * and TOneFileAsync<T> tasks (USA (GUPE8P) .sbss 0x805EE190; defined in UnkFile_8004CFB0.cpp). */
extern Task *lbl_805EE190;
/* Count of asynchronous TOneFileAsync<T> loads in flight, checked by
 * StageAction::EndAction::fn_8017458C (USA (GUPE8P) .sbss 0x805EE194; defined in
 * UnkFile_8004CFB0.cpp). */
extern s32 lbl_805EE194;

#endif
