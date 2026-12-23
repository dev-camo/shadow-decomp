/* UnkFile_8004CFB0 (placeholder name, USA 0x8004AC50..0x8004D3FC) loads and releases .one
 * archives. TOneFileAsync<T> loads individual entries. TOneFileNotice delivers completion
 * callbacks for synchronous copies on the next task update. */
#include "Game/UnkFile_8004CFB0.h"
#include "Game/Heap.h"
#include "Game/Singleton.h"
#include "Game/TExpandBG.h"
#include "Game/TOneFileAsyncManager.h"
#include "Game/Task.h"
#include "Game/Thread.h"
#include "Game/UnkArchive_8004CA28.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkRasterCache_802E0514.h"
#include "Game/fn_80043C58.h"
#include "rw/rpdmorph.h"
#include "rw/rpuvanim.h"
#include "rw/rpworld.h"
#include "rw/rtdict.h"
#include "rw/rwcore.h"
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <typeinfo>

/* Parent task for TOneFileAsync<T> and TOneFileNotice (USA .sbss 0x805EE190; stored by
 * fn_801E2234 in GameSystem.cpp). */
Task *lbl_805EE190;
/* Count of active asynchronous TOneFileAsync<T> tasks (USA .sbss 0x805EE194; read by
 * StageActionEndAction). */
s32 lbl_805EE194;

extern "C" {
void fn_8004CD10(UnkFile_8004CFB0 *file);
void fn_8004CC00(UnkFileRequest_80045044 *request);
bool fn_8004CB20(UnkFile_8004CFB0 *file);
bool fn_8004CA98(UnkFile_8004CFB0 *file, void *buffer, u32 size);
void fn_8004AD5C(ExpandCallback callback, int size, void *user);
}

/* Task that delivers a synchronous copy completion on the next task update (class name from RTTI;
 * member names inferred; constructor stores the original "TOneFileNoice" typo). Update assumes
 * m_callback is non-null. */
class TOneFileNotice : public Task {
  public:
    TOneFileNotice(Task *parent, ExpandCallback callback, int size, void *arg);
    virtual ~TOneFileNotice();
    virtual void Update(float);

    /* 0x28 */ ExpandCallback m_callback;
    /* 0x2C */ int m_size;
    /* 0x30 */ void *m_arg;
    /* 0x34 */ u32 field_0x34;
};
CHECK_SIZEOF(TOneFileNotice, 0x38);

/* Asynchronous (or synchronously stepped) loader task for one entry of an UnkFile_8004CFB0 archive
 * (class name from RTTI; member and method names Step, ReadStream and OnReadDone inferred). Step
 * assumes m_archive is non-null/loaded and fn_8004CA28(m_archive, m_index) is non-null; the
 * fallback heap-1 allocation in state 0 and RwStreamOpen result in state 2 are unchecked, matching
 * the original. On the failed-read path (m_mem.length == 0 in state 1), the original frees m_buf
 * without clearing it (causing state 4 to free m_buf a second time for T != void), leaves the task
 * in TOneFileAsyncManager's list and jumps to state 4 where m_stream is tested even though the
 * constructor never initializes it; portable builds (!SHADOW_MATCHING) clear m_buf after the first
 * free, remove the task from the list and initialize m_stream to NULL. */
template <class T> class TOneFileAsync : public Task {
  public:
    typedef UnkArchiveCallback_8004C358 Callback;

    TOneFileAsync(Task *parent, UnkFile_8004CFB0 *archive, int index, Callback callback,
                  void *user);
    virtual ~TOneFileAsync() {}
    virtual void Update(float) {
        Step(NULL);
    }

    static void OnReadDone(int size, void *arg);
    void ReadStream(RwTexDictionary *texDict);
    bool Step(T **outResult) {
        switch (m_state) {
        case 0: {
            if (TOneFileAsyncManagerSingleton::Instance()->GetCount() >= 0x10) {
                return false;
            }
            UnkArchiveEntry_8004CA28 *entry = fn_8004CA28(m_archive, m_index);
            m_buf = fn_80049B90((entry->field_0x2C + 0x401F) & ~0x1F, 2);
            if (m_buf != NULL) {
                fn_80049B34(m_buf);
                entry = fn_8004CA28(m_archive, m_index);
                m_buf = fn_80049B90((entry->field_0x2C + 0x1F) & ~0x1F, 2);
            }
            if (m_buf == NULL) {
                entry = fn_8004CA28(m_archive, m_index);
                m_buf = fn_80049B90((entry->field_0x2C + 0x1F) & ~0x1F, 1);
            }
            TOneFileAsyncManagerSingleton::Instance()->Add(this, m_archive, m_index);
            if (m_callback != NULL) {
                fn_8004C748(m_archive, m_index, m_buf, OnReadDone, this);
                m_reading = true;
            } else {
                m_mem.length = fn_8004C748(m_archive, m_index, m_buf, NULL, NULL);
                m_reading = false;
            }
            m_state = 1;
            return false;
        }
        case 1:
            if (!m_reading) {
                if (m_mem.length == 0) {
                    fn_80049B34(m_buf);
                    //! @bug The task stays registered, and the end of the stage waits until the
                    //! list is empty. Non-void loaders free a non-null buffer again in state 4.
                    /* Matching workaround: only portable builds clear the pointer and remove the
                     * task. Revisit if the failed-read path changes. */
#ifndef SHADOW_MATCHING
                    m_buf = NULL;
                    TOneFileAsyncManagerSingleton::Instance()->Remove(this);
#endif
                    m_state = 4;
                    return false;
                }
                m_state = 2;
                TOneFileAsyncManagerSingleton::Instance()->Remove(this);
            }
            return false;
        case 2:
            m_mem.start = static_cast<RwUInt8 *>(m_buf);
            m_stream = RwStreamOpen(rwSTREAMMEMORY, rwSTREAMREAD, &m_mem);
            ReadStream(m_texDict);
            m_state = 4;
            break;
        case 3:
            if (m_done) {
                m_state = 4;
            }
            break;
        case 4:
            if (typeid(T *) != typeid(void *)) {
                if (m_buf != NULL) {
                    fn_80049B34(m_buf);
                    m_buf = NULL;
                }
            }
            if (m_stream != NULL) {
                RwStreamClose(m_stream, NULL);
            }
            if (outResult != NULL) {
                *outResult = m_result;
            }
            if (m_callback != NULL) {
                m_callback(m_result, m_user);
                m_archive->field_0x54--;
                lbl_805EE194--;
            }
            Finish();
            return true;
        }
        return false;
    }

    static const char *s_name;

    /* 0x28 */ int m_state;
    /* 0x2C */ Callback m_callback;
    /* 0x30 */ void *m_user;
    /* 0x34 */ int m_index;
    /* 0x38 */ void *m_buf;
    /* 0x3C */ T *m_result;
    /* 0x40 */ UnkFile_8004CFB0 *m_archive;
    /* 0x44 */ RwMemory m_mem;
    /* 0x4C */ RwStream *m_stream;
    /* 0x50 */ bool m_reading;
    /* 0x54 */ RwTexDictionary *m_texDict;
    /* 0x58 */ bool m_done;
    /* 0x5C */ u32 field_0x5C;
};
CHECK_SIZEOF(TOneFileAsync<void>, 0x60);

/* Matching workaround: all six constructors load the same statically initialized pointer
 * after the RTTI (USA 0x805E3940). A template static gives a weak pointer there. The linker
 * drops the five unreferenced copies. The owner TOneFileAsync<void> and the name s_name
 * are inferred. Revisit when the original owner is identified. */
template <class T> const char *TOneFileAsync<T>::s_name = "TOneFileAsync";

template <> inline void TOneFileAsync<void>::ReadStream(RwTexDictionary *) {
    m_result = m_buf;
}

template <> inline void TOneFileAsync<RwTexDictionary>::ReadStream(RwTexDictionary *) {
    if (RwStreamFindChunk(m_stream, 0x16, NULL, NULL)) {
        m_result = RwTexDictionaryStreamRead(m_stream);
        fn_802E0658(m_result);
    }
}

template <> inline void TOneFileAsync<RpClump>::ReadStream(RwTexDictionary *texDict) {
    if (RwStreamFindChunk(m_stream, 0x10, NULL, NULL)) {
        RwTexDictionarySetCurrent(texDict);
        m_result = RpClumpStreamRead(m_stream);
    }
}

template <> inline void TOneFileAsync<RtDict>::ReadStream(RwTexDictionary *) {
    if (RwStreamFindChunk(m_stream, 0x2B, NULL, NULL)) {
        m_result = RtDictSchemaStreamReadDict(&lbl_8056D748, m_stream);
    }
}

template <> inline void TOneFileAsync<RpWorld>::ReadStream(RwTexDictionary *texDict) {
    if (RwStreamFindChunk(m_stream, 0xB, NULL, NULL)) {
        RwTexDictionarySetCurrent(texDict);
        m_result = RpWorldStreamRead(m_stream);
    }
}

template <> inline void TOneFileAsync<RpDMorphAnimation>::ReadStream(RwTexDictionary *) {
    if (RwStreamFindChunk(m_stream, 0x1E, NULL, NULL)) {
        m_result = RpDMorphAnimationStreamRead(m_stream);
    }
}

template <class T>
inline TOneFileAsync<T>::TOneFileAsync(Task *parent, UnkFile_8004CFB0 *archive, int index,
                                       Callback callback, void *user)
    : Task(parent) {
    m_name = TOneFileAsync<void>::s_name;
    m_callback = callback;
    m_user = user;
    m_state = 0;
    m_index = index;
    m_result = NULL;
    m_archive = archive;
    //! @bug A failed read skips state 2, so state 4 tests an unset stream.
    /* Matching workaround: only portable builds initialize it. Revisit if the allocation
     * path is found to clear the storage. */
#ifndef SHADOW_MATCHING
    m_stream = NULL;
#endif
    m_texDict = RwTexDictionaryGetCurrent();
    SetUpdateWhilePaused();
    if (m_callback != NULL) {
        m_archive->field_0x54++;
        lbl_805EE194++;
    }
}

template <class T> inline void TOneFileAsync<T>::OnReadDone(int size, void *arg) {
    TOneFileAsync<T> *self = static_cast<TOneFileAsync<T> *>(arg);
    self->m_mem.length = size;
    self->m_reading = false;
}

/* Matching workaround: fn_8004CAF8 and six other tests in this file check the buffer
 * before the name. This inline helper and its name are inferred. Passing a pointer to const
 * adds an instruction to fn_8004CB20. Revisit if the original declaration is found. */
static inline bool IsLoaded(const UnkFile_8004CFB0 &file) {
    if (file.m_asyncBuf.ptr != NULL) {
        return true;
    }
    return file.field_0x0[0] != '\0';
}

UnkFile_8004CFB0::UnkFile_8004CFB0(const char *name, Sonicteam::System::IHeap *heap) {
    field_0x54 = 0;
    field_0x50 = 0;
    m_heap = heap;
    field_0x0[0] = '\0';
    memset(&m_asyncBuf, 0, sizeof(m_asyncBuf));
    memset(&m_data, 0, sizeof(m_data));
    m_header = NULL;
    m_loading = false;
    if (name != NULL) {
        fn_8004CDF4(this, name);
    }
}

UnkFile_8004CFB0::~UnkFile_8004CFB0() {
    fn_8004CB20(this);
}

extern "C" bool fn_8004CDF4(UnkFile_8004CFB0 *file, const char *name) {
    if (file->m_loading) {
        return false;
    }
    if (name == NULL) {
        if (IsLoaded(*file)) {
            return true;
        }
        fn_8004CB20(file);
        return false;
    }
    if (strcmp(file->field_0x0, name) == 0) {
        return true;
    }
    fn_8004CB20(file);

    void *buffer;
    RwStream *stream = UnkFileManager_800371D8::Instance()->OpenStream(name);
    if (stream == NULL) {
        return false;
    }
    /* Unchecked: RwStreamReadChunkHeaderInfo's return value is ignored; on allocation failure the
     * stream is not closed; strcpy into the 0x2C-byte field_0x0 does not check length. */
    RwChunkHeaderInfo chunk;
    RwStreamReadChunkHeaderInfo(stream, &chunk);
    u32 length = chunk.length;
    fn_80049B14(0x40);
    if (file->m_heap != NULL) {
        buffer = file->m_heap->Alloc(length);
        fn_80049AF4();
    } else {
        buffer = fn_80049B90(length, 2);
        fn_80049AF4();
    }
    if (buffer == NULL) {
        return false;
    }
    chunk.length = RwStreamRead(stream, buffer, chunk.length);
    RwStreamClose(stream, NULL);
    strcpy(file->field_0x0, name);
    file->m_data.ptr = buffer;
    file->m_data.size = chunk.length;
    file->m_header = static_cast<UnkArchiveHeader_8004CFB0 *>(file->m_data.ptr);
    fn_8004CD10(file);
    return true;
}

#ifndef SHADOW_MATCHING
static std::uint32_t ReadArchiveWord(const void *address) {
    const u8 *bytes = static_cast<const u8 *>(address);
    return bytes[0] | (bytes[1] << 8) | (bytes[2] << 16) |
           (static_cast<std::uint32_t>(bytes[3]) << 24);
}
#endif

extern "C" void fn_8004CD10(UnkFile_8004CFB0 *file) {
    float version;
    /* The archive header must contain a version. The game ignores the conversion result. */
    sscanf(reinterpret_cast<const char *>(file->m_header), "One Ver %f", &version);
#ifdef SHADOW_MATCHING
    fn_80043D0C(&file->m_header->m_entryCount, 4);
#else
    file->m_header->m_entryCount = ReadArchiveWord(&file->m_header->m_entryCount);
#endif
    for (int i = 0; i < file->m_header->m_entryCount + 2; i++) {
        UnkArchiveEntry_8004CA28 *entry = fn_8004CA28(file, i);
        if (entry != NULL) {
            if (version <= 0.59f) {
#ifdef SHADOW_MATCHING
                UnkArchiveEntryOld_8004CA28 *old =
                    reinterpret_cast<UnkArchiveEntryOld_8004CA28 *>(entry);
#else
                /* Copy the old prefix so the two layouts do not alias. */
                UnkArchiveEntryOld_8004CA28 original;
                memcpy(&original, entry, sizeof(original));
                const UnkArchiveEntryOld_8004CA28 *old = &original;
#endif
                entry->field_0x34 = old->words[2];
                entry->field_0x30 = old->words[1];
                entry->field_0x2C = old->words[0];
            }
#ifdef SHADOW_MATCHING
            fn_80043D0C(&entry->field_0x2C, 4);
            fn_80043D0C(&entry->field_0x30, 4);
            fn_80043D0C(&entry->field_0x34, 4);
            /* Turns the 32-bit file offset into a pointer in place (assumes 32-bit pointers). */
            entry->field_0x30 =
                reinterpret_cast<std::uintptr_t>(file->m_header) + entry->field_0x30;
#else
            entry->field_0x2C = ReadArchiveWord(&entry->field_0x2C);
            entry->field_0x30 = ReadArchiveWord(&entry->field_0x30);
            entry->field_0x34 = ReadArchiveWord(&entry->field_0x34);
#endif
        }
    }
}

extern "C" bool fn_8004CC6C(UnkFile_8004CFB0 *file, const char *name, void (*callback)(void *),
                            void *user, void *buffer, u32 size) {
    if (file->m_loading) {
        return false;
    }
    fn_8004CB20(file);
    UnkFileRequest_80045044 request;
    request.path = name;
    request.data = buffer;
    request.field_0x8 = size;
    request.callback = fn_8004CC00;
    request.userData = file;
    //! @bug Enqueue copies the unset sixth word (USA 0x800455A0).
    /* Matching workaround: the release builds store only five words. Clear the last word in
     * portable builds. Revisit if an earlier store is found. */
#ifndef SHADOW_MATCHING
    request.field_0x14 = 0;
#endif
    file->m_callback = callback;
    file->m_user = user;
    if (UnkFileManager_800371D8::Instance()->LoadAsync(&request, 1)) {
        file->m_loading = true;
        return true;
    }
    return false;
}

extern "C" void fn_8004CC00(UnkFileRequest_80045044 *request) {
    UnkFile_8004CFB0 *file = static_cast<UnkFile_8004CFB0 *>(request->userData);
    if (request->data != NULL) {
        fn_8004CA98(file, request->data, request->field_0x8);
        if (file->m_callback != NULL) {
            file->m_callback(file->m_user);
        }
    } else {
        /* Original behaviour: m_header is null here (cleared by fn_8004CC6C's fn_8004CB20 call),
         * so fn_8004CD10 passes null to sscanf. */
        fn_8004CD10(file);
    }
    file->m_loading = false;
}

extern "C" bool fn_8004CB20(UnkFile_8004CFB0 *file) {
    if (IsLoaded(*file)) {
        if (file->m_asyncBuf.ptr != NULL) {
            if (file->m_heap != NULL) {
                file->m_heap->Free(file->m_asyncBuf.ptr);
            } else {
                fn_80049B34(file->m_asyncBuf.ptr);
            }
            memset(&file->m_asyncBuf, 0, sizeof(file->m_asyncBuf));
        } else {
            void *ptr = file->m_data.ptr;
            if (file->m_heap != NULL) {
                file->m_heap->Free(ptr);
            } else {
                fn_80049B34(ptr);
            }
        }
        file->m_header = NULL;
        file->m_data.ptr = NULL;
        file->field_0x0[0] = '\0';
        return true;
    }
    return false;
}

extern "C" bool fn_8004CAF8(const UnkFile_8004CFB0 *file) {
    return IsLoaded(*file);
}

extern "C" bool fn_8004CA98(UnkFile_8004CFB0 *file, void *buffer, u32 size) {
    fn_8004CB20(file);
    file->m_asyncBuf.ptr = buffer;
    file->m_asyncBuf.size = size;
    /* Skips the 0xC-byte RenderWare chunk header (unchecked: wraps if size < 0xC). */
    buffer = static_cast<u8 *>(buffer) + 0xC;
    file->m_data.ptr = buffer;
    file->m_data.size = size - 0xC;
    file->m_header = static_cast<UnkArchiveHeader_8004CFB0 *>(file->m_data.ptr);
    fn_8004CD10(file);
    return true;
}

extern "C" UnkArchiveEntry_8004CA28 *fn_8004CA28(const UnkFile_8004CFB0 *archive, int index) {
    if (!IsLoaded(*archive)) {
        return NULL;
    }
    if (index < 2) {
        return NULL;
    }
    if (index >= archive->m_header->m_entryCount + 2) {
        return NULL;
    }
    /* Index counts from 0x34 into the header, so the first returned entry (index 2) is at 0xA4. */
    return reinterpret_cast<UnkArchiveEntry_8004CA28 *>(reinterpret_cast<u8 *>(archive->m_header) +
                                                        index * sizeof(UnkArchiveEntry_8004CA28) +
                                                        0x34);
}

extern "C" int fn_8004C910(const UnkFile_8004CFB0 *file, const char *name) {
    if (!IsLoaded(*file)) {
        return -1;
    }
    if (name == NULL) {
        return -1;
    }
    /* Unchecked: if name has 0x2C or more characters before its terminator, upper is left
     * unterminated. */
    char upper[0x2C];
    for (int i = 0; i < static_cast<int>(sizeof(upper)); i++) {
        if (name[i] >= 'a' && name[i] <= 'z') {
            upper[i] = name[i] - ('a' - 'A');
        } else {
            upper[i] = name[i];
        }
        if (upper[i] == '\0') {
            break;
        }
    }
    UnkArchiveHeader_8004CFB0 *header = file->m_header;
    for (int i = 2; i < header->m_entryCount + 2; i++) {
        UnkArchiveEntry_8004CA28 *entry = fn_8004CA28(file, i);
        if (entry == NULL) {
            break;
        }
        if (strcmp(entry->name, upper) == 0) {
            return i;
        }
    }
    return -1;
}

extern "C" int fn_8004C850(const UnkFile_8004CFB0 *file, const char *substring, int start) {
    if (!IsLoaded(*file)) {
        return -1;
    }
    if (substring == NULL) {
        return -1;
    }
    UnkArchiveHeader_8004CFB0 *header = file->m_header;
    for (int i = start; i < header->m_entryCount + 2; i++) {
        UnkArchiveEntry_8004CA28 *entry = fn_8004CA28(file, i);
        if (entry == NULL) {
            break;
        }
        if (strstr(entry->name, substring) != NULL) {
            return i;
        }
    }
    return -1;
}

/* Matching workaround: the game stores a pointer in the entry's 32-bit offset field.
 * Portable builds keep the offset and add the base here. A shared local in fn_8004C748
 * adds an instruction. Revisit if the original entry accessors are identified. */
static inline const u8 *EntryData(const UnkFile_8004CFB0 *archive,
                                  const UnkArchiveEntry_8004CA28 *entry) {
#ifdef SHADOW_MATCHING
    return reinterpret_cast<const u8 *>(entry->field_0x30);
#else
    return reinterpret_cast<const u8 *>(archive->m_header) + entry->field_0x30;
#endif
}

extern "C" u32 fn_8004C748(const UnkFile_8004CFB0 *archive, int index, void *buffer,
                           ExpandCallback callback, void *user) {
    u32 result = 0;
    if (!IsLoaded(*archive)) {
        return 0;
    }
    UnkArchiveEntry_8004CA28 *entry = fn_8004CA28(archive, index);
    if (entry != NULL) {
        if (entry->field_0x34 & 1) {
            if (callback != NULL) {
                TExpandBG::fn_803591B8();
                TExpandBG *bg = new TExpandBG(EntryData(archive, entry), static_cast<u8 *>(buffer),
                                              callback, user);
                bg->Resume();
            } else {
                result = fn_80043FB8(EntryData(archive, entry), buffer);
            }
        } else {
            memcpy(buffer, EntryData(archive, entry), entry->field_0x2C);
            if (callback != NULL) {
                fn_8004AD5C(callback, entry->field_0x2C, user);
            }
            return entry->field_0x2C;
        }
    }
    return result;
}

void *fn_8004C358(UnkFile_8004CFB0 *archive, int index, UnkArchiveCallback_8004C358 callback,
                  void *user) {
    TOneFileAsync<void> *task =
        new TOneFileAsync<void>(lbl_805EE190, archive, index, callback, user);
    if (callback != NULL) {
        return NULL;
    }
    void *result;
    while (!task->Step(&result)) {
    }
    return result;
}

RwTexDictionary *fn_8004BF40(UnkFile_8004CFB0 *archive, int index,
                             UnkArchiveCallback_8004C358 callback, void *user) {
    TOneFileAsync<RwTexDictionary> *task =
        new TOneFileAsync<RwTexDictionary>(lbl_805EE190, archive, index, callback, user);
    if (callback != NULL) {
        return NULL;
    }
    RwTexDictionary *result;
    while (!task->Step(&result)) {
    }
    return result;
}

RpClump *fn_8004BB24(UnkFile_8004CFB0 *archive, int index, UnkArchiveCallback_8004C358 callback,
                     void *user) {
    TOneFileAsync<RpClump> *task =
        new TOneFileAsync<RpClump>(lbl_805EE190, archive, index, callback, user);
    if (callback != NULL) {
        return NULL;
    }
    RpClump *result;
    while (!task->Step(&result)) {
    }
    return result;
}

RtDict *fn_8004B70C(UnkFile_8004CFB0 *archive, int index, UnkArchiveCallback_8004C358 callback,
                    void *user) {
    TOneFileAsync<RtDict> *task =
        new TOneFileAsync<RtDict>(lbl_805EE190, archive, index, callback, user);
    if (callback != NULL) {
        return NULL;
    }
    RtDict *result;
    while (!task->Step(&result)) {
    }
    return result;
}

RpWorld *fn_8004B2F0(UnkFile_8004CFB0 *archive, int index, UnkArchiveCallback_8004C358 callback,
                     void *user) {
    TOneFileAsync<RpWorld> *task =
        new TOneFileAsync<RpWorld>(lbl_805EE190, archive, index, callback, user);
    if (callback != NULL) {
        return NULL;
    }
    RpWorld *result;
    while (!task->Step(&result)) {
    }
    return result;
}

RpDMorphAnimation *fn_8004ADB0(UnkFile_8004CFB0 *archive, int index,
                               UnkArchiveCallback_8004C358 callback, void *user) {
    TOneFileAsync<RpDMorphAnimation> *task =
        new TOneFileAsync<RpDMorphAnimation>(lbl_805EE190, archive, index, callback, user);
    if (callback != NULL) {
        return NULL;
    }
    RpDMorphAnimation *result;
    while (!task->Step(&result)) {
    }
    return result;
}

extern "C" void fn_8004AD5C(ExpandCallback callback, int size, void *user) {
    new TOneFileNotice(lbl_805EE190, callback, size, user);
}

TOneFileNotice::TOneFileNotice(Task *parent, ExpandCallback callback, int size, void *arg)
    : Task(parent), m_callback(callback), m_size(size), m_arg(arg) {
    m_name = "TOneFileNoice";
    SetUpdateWhilePaused();
}

void TOneFileNotice::Update(float) {
    m_callback(m_size, m_arg);
    Finish();
}

TOneFileNotice::~TOneFileNotice() {}
