/* The class of the ".one" archives and the tasks that load files from them (USA (GUPE8P)
 * 0x8004AC50..0x8004D3FC). The file is named after the class, without its T (see
 * VehicleCar.cpp). */
#include "Game/System/OneFile.h"
#include "Game/System/Heap.h"
#include "Game/System/Singleton.h"
#include "Game/System/ExpandBG.h"
#include "Game/System/OneFileAsyncManager.h"
#include "Game/System/Task.h"
#include "Game/System/Thread.h"
#include "Game/System/Memory.h"
#include "Game/System/FileManager.h"
#include "Game/System/RasterCache.h"
#include "Game/System/Endian.h"
#include "layout_check.h"
#include "rw/rpdmorph.h"
#include "rw/rpuvanim.h"
#include "rw/rpworld.h"
#include "rw/rtdict.h"
#include "rw/rwcore.h"
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <typeinfo>

/* An entry of an archive up to version 0.59. Its name is shorter, and the three words stand where
 * the end of the name is in later versions (the record's name is inferred). */
struct OldOneFileEntry {
    /* 0x00 */ char name[0x20];
    /* 0x20 */ std::uint32_t size;
    /* 0x24 */ std::uint32_t offset;
    /* 0x28 */ std::uint32_t flags;
};
CHECK_SIZEOF(OldOneFileEntry, 0x2C);

Task *g_oneFileTaskParent;
int g_oneFileLoadCount;

/* The names of these three functions are inferred. */
static void ConvertHeader(TOneFile *file);
static void OnFileRead(FileRequest *request);
static void CreateOneFileNotice(ExpandCallback callback, int size, void *user);

/* The task that calls OpenData's callback for contents that needed no expanding: its first update
 * does it and ends the task (class name from RTTI; the names of the members are inferred). */
class TOneFileNotice : public Task {
  public:
    TOneFileNotice(Task *parent, ExpandCallback callback, int size, void *user);
    virtual ~TOneFileNotice();
    virtual void Update(float);

    /* 0x28 */ ExpandCallback m_callback;
    /* 0x2C */ int m_size;
    /* 0x30 */ void *m_user;
};
CHECK_SIZEOF(TOneFileNotice, 0x38);

/* Rounds a size up to a multiple of alignment, which is a power of two (name inferred). The PS2
 * release (SLUS-21261) has a copy at 0x46E200, which adds alignment before it takes 1 away. AlignUp
 * (see AlignUp.h) does it the other way round there. */
static inline u32 RoundUp(u32 size, u32 alignment) {
    return (size + alignment - 1) & ~(alignment - 1);
}

/* Make the object from a file's contents: stream reads buffer, and textures is the dictionary for
 * the object's materials. TOneFileAsync calls the one for its type (names inferred). The PS2
 * release (SLUS-21261) has the six functions behind TOneFile's constructor, from the last one at
 * 0x46FF80 to the first one at 0x470130. */
static void ReadObject(RwStream *&stream, RwTexDictionary *&dictionary, RwTexDictionary *textures,
                       void *buffer) {
    if (RwStreamFindChunk(stream, rwID_TEXDICTIONARY, NULL, NULL)) {
        dictionary = RwTexDictionaryStreamRead(stream);
        RasterCacheAddTexDictionary(dictionary);
    }
}

static void ReadObject(RwStream *&stream, RpClump *&clump, RwTexDictionary *textures,
                       void *buffer) {
    if (RwStreamFindChunk(stream, rwID_CLUMP, NULL, NULL)) {
        RwTexDictionarySetCurrent(textures);
        clump = RpClumpStreamRead(stream);
    }
}

static void ReadObject(RwStream *&stream, RpWorld *&world, RwTexDictionary *textures,
                       void *buffer) {
    if (RwStreamFindChunk(stream, rwID_WORLD, NULL, NULL)) {
        RwTexDictionarySetCurrent(textures);
        world = RpWorldStreamRead(stream);
    }
}

static void ReadObject(RwStream *&stream, RtDict *&animations, RwTexDictionary *textures,
                       void *buffer) {
    if (RwStreamFindChunk(stream, 0x2B /* a UV animation dictionary */, NULL, NULL)) {
        animations = RtDictSchemaStreamReadDict(&lbl_8056D748, stream);
    }
}

static void ReadObject(RwStream *&stream, RpDMorphAnimation *&animation, RwTexDictionary *textures,
                       void *buffer) {
    if (RwStreamFindChunk(stream, rwID_DMORPHANIMATION, NULL, NULL)) {
        animation = RpDMorphAnimationStreamRead(stream);
    }
}

static void ReadObject(RwStream *&stream, void *&contents, RwTexDictionary *textures,
                       void *buffer) {
    contents = buffer;
}

/* The task that loads a file of an archive and makes the object T from it, or leaves its contents
 * as they are when T is void (class name from RTTI; all other names are inferred). With a callback
 * the task manager updates it; otherwise the function that created it calls Step until the file is
 * loaded. */
template <class T> class TOneFileAsync : public Task {
  public:
    /* The PS2 release (SLUS-21261) keeps the state as one byte (0x46F2FC), so it is an
     * enumeration. */
    enum State {
        STATE_START,  /* waits until fewer than 16 files are being read, then reads this one */
        STATE_READ,   /* waits for the end of the read */
        STATE_CREATE, /* makes the object */
        STATE_WAIT,   /* waits for m_done; no code enters this state */
        STATE_FINISH  /* frees the buffer and passes the result on */
    };

    TOneFileAsync(Task *parent, TOneFile *archive, int index, OneFileCallback callback, void *user);
    virtual ~TOneFileAsync() {}
    virtual void Update(float) {
        Step(NULL);
    }

    /* OpenData's callback. */
    static void OnReadDone(int size, void *user);
    /* Does the work of the current state. Returns true after the last one; result, when it is not
     * null, then receives the object. */
    bool Step(T **result) {
        switch (m_state) {
        case STATE_START: {
            if (TOneFileAsyncManagerSingleton::Instance()->GetCount() >= 0x10) {
                return false;
            }
            /* The buffer comes from the third heap only when 0x4000 more bytes fit there. */
            OneFileEntry *entry = m_archive->GetEntry(m_index);
            m_buffer = AllocateMemory(RoundUp(entry->size + 0x4000, 0x20), HEAP_ETC);
            if (m_buffer) {
                FreeMemory(m_buffer);
                entry = m_archive->GetEntry(m_index);
                m_buffer = AllocateMemory(RoundUp(entry->size, 0x20), HEAP_ETC);
            }
            if (!m_buffer) {
                entry = m_archive->GetEntry(m_index);
                m_buffer = AllocateMemory(RoundUp(entry->size, 0x20), HEAP_EVENT);
            }
            TOneFileAsyncManagerSingleton::Instance()->Add(this, m_archive, m_index);
            if (m_callback) {
                m_archive->OpenData(m_index, m_buffer, OnReadDone, this);
                m_reading = true;
            } else {
                m_memory.length = m_archive->OpenData(m_index, m_buffer, NULL, NULL);
                m_reading = false;
            }
            m_state = STATE_READ;
            return false;
        }
        case STATE_READ:
            if (!m_reading) {
                if (m_memory.length == 0) {
                    FreeMemory(m_buffer);
                    //! @bug The task stays registered, and the end of the stage waits until the
                    //! list is empty. Unless T is void, STATE_FINISH frees the buffer again.
                    /* Matching workaround: only portable builds clear the pointer and remove the
                     * task. Revisit if the failed-read path changes. */
#ifndef SHADOW_MATCHING
                    m_buffer = NULL;
                    TOneFileAsyncManagerSingleton::Instance()->Remove(this);
#endif
                    m_state = STATE_FINISH;
                    return false;
                }
                m_state = STATE_CREATE;
                TOneFileAsyncManagerSingleton::Instance()->Remove(this);
            }
            return false;
        case STATE_CREATE:
            m_memory.start = static_cast<RwUInt8 *>(m_buffer);
            m_stream = RwStreamOpen(rwSTREAMMEMORY, rwSTREAMREAD, &m_memory);
            ReadObject(m_stream, m_result, m_textures, m_buffer);
            m_state = STATE_FINISH;
            break;
        case STATE_WAIT:
            if (m_done) {
                m_state = STATE_FINISH;
            }
            break;
        case STATE_FINISH:
            if (typeid(T *) != typeid(void *)) {
                if (m_buffer) {
                    FreeMemory(m_buffer);
                    m_buffer = NULL;
                }
            }
            if (m_stream) {
                RwStreamClose(m_stream, NULL);
            }
            if (result) {
                *result = m_result;
            }
            if (m_callback) {
                m_callback(m_result, m_user);
                m_archive->EndLoad();
            }
            Finish();
            return true;
        }
        return false;
    }

    static const char *s_name;

    /* 0x28 */ State m_state;
    /* 0x2C */ OneFileCallback m_callback;
    /* 0x30 */ void *m_user;
    /* 0x34 */ int m_index;
    /* 0x38 */ void *m_buffer; /* the file's contents */
    /* 0x3C */ T *m_result;
    /* 0x40 */ TOneFile *m_archive;
    /* 0x44 */ RwMemory m_memory; /* what m_stream reads: m_buffer and the size of the contents */
    /* 0x4C */ RwStream *m_stream;
    /* 0x50 */ bool m_reading;
    /* 0x54 */ RwTexDictionary *m_textures; /* the current dictionary when the task was created */
    /* 0x58 */ bool m_done;                 /* nothing sets it */
};
CHECK_SIZEOF(TOneFileAsync<void>, 0x60);

/* Matching workaround: all six constructors load the same statically initialized pointer
 * after the RTTI (USA 0x805E3940). A template static gives a weak pointer there. The linker
 * drops the five unreferenced copies. The owner TOneFileAsync<void> and the name s_name
 * are inferred. Revisit when the original owner is identified. */
template <class T> const char *TOneFileAsync<T>::s_name = "TOneFileAsync";

template <class T>
inline TOneFileAsync<T>::TOneFileAsync(Task *parent, TOneFile *archive, int index,
                                       OneFileCallback callback, void *user)
    : Task(parent) {
    m_name = TOneFileAsync<void>::s_name;
    m_callback = callback;
    m_user = user;
    m_state = STATE_START;
    m_index = index;
    m_result = NULL;
    m_archive = archive;
    //! @bug A failed read skips STATE_CREATE, so STATE_FINISH tests an unset stream.
    /* Matching workaround: only portable builds initialize it. Revisit if the allocation
     * path is found to clear the storage. */
#ifndef SHADOW_MATCHING
    m_stream = NULL;
#endif
    m_textures = RwTexDictionaryGetCurrent();
    SetUpdateWhilePaused();
    if (m_callback) {
        m_archive->BeginLoad();
    }
}

template <class T> inline void TOneFileAsync<T>::OnReadDone(int size, void *user) {
    TOneFileAsync<T> *self = static_cast<TOneFileAsync<T> *>(user);
    self->m_memory.length = size;
    self->m_reading = false;
}

TOneFile::TOneFile(const char *name, Sonicteam::System::IHeap *heap) {
    m_loadCount = 0;
    field_0x50 = 0;
    m_heap = heap;
    m_name[0] = '\0';
    memset(&m_file, 0, sizeof(m_file));
    memset(&m_data, 0, sizeof(m_data));
    m_header = NULL;
    m_loading = false;
    if (name) {
        LoadOneFile(name);
    }
}

TOneFile::~TOneFile() {
    ReleaseOneFile();
}

inline void *TOneFile::AllocateBuffer(u32 size) {
    SetMemoryAlignment(0x40);
    if (m_heap) {
        void *buffer = m_heap->Alloc(size);
        ResetMemoryAlignment();
        return buffer;
    }
    void *buffer = AllocateMemory(size, HEAP_ETC);
    ResetMemoryAlignment();
    return buffer;
}

bool TOneFile::LoadOneFile(const char *name) {
    if (m_loading) {
        return false;
    }
    if (!name) {
        if (Exist()) {
            return true;
        }
        ReleaseOneFile();
        return false;
    }
    if (strcmp(m_name, name) == 0) {
        return true;
    }
    ReleaseOneFile();

    RwStream *stream = FileManager::Instance()->OpenStream(name);
    if (!stream) {
        return false;
    }
    /* Nothing checks the chunk's type or that the name fits in m_name. The stream stays open when
     * there is no memory for the archive. */
    RwChunkHeaderInfo chunk;
    RwStreamReadChunkHeaderInfo(stream, &chunk);
    void *buffer = AllocateBuffer(chunk.length);
    if (!buffer) {
        return false;
    }
    chunk.length = RwStreamRead(stream, buffer, chunk.length);
    RwStreamClose(stream, NULL);
    strcpy(m_name, name);
    m_data.start = static_cast<RwUInt8 *>(buffer);
    m_data.length = chunk.length;
    m_header = reinterpret_cast<OneFileHeader *>(m_data.start);
    ConvertHeader(this);
    return true;
}

#ifndef SHADOW_MATCHING
static std::uint32_t ReadArchiveWord(const void *address) {
    const u8 *bytes = static_cast<const u8 *>(address);
    return bytes[0] | (bytes[1] << 8) | (bytes[2] << 16) |
           (static_cast<std::uint32_t>(bytes[3]) << 24);
}
#endif

/* Swaps the bytes of the header's words, brings the entries of an old archive into the present form
 * and replaces the offsets of the contents with their addresses. */
static void ConvertHeader(TOneFile *file) {
    /* It stays unset when the archive does not begin with this text. */
    float version;
    sscanf(file->m_header->version, "One Ver %f", &version);
#ifdef SHADOW_MATCHING
    SwapWords(&file->m_header->entryCount, 4);
#else
    file->m_header->entryCount = ReadArchiveWord(&file->m_header->entryCount);
#endif
    for (int i = 0; i < file->m_header->entryCount + TOneFile::FIRST_FILE; i++) {
        OneFileEntry *entry = file->GetEntry(i);
        if (entry) {
            if (version <= 0.59f) {
#ifdef SHADOW_MATCHING
                OldOneFileEntry *old = reinterpret_cast<OldOneFileEntry *>(entry);
#else
                /* Copy the old prefix so the two layouts do not alias. */
                OldOneFileEntry original;
                memcpy(&original, entry, sizeof(original));
                const OldOneFileEntry *old = &original;
#endif
                entry->flags = old->flags;
                entry->offset = old->offset;
                entry->size = old->size;
            }
#ifdef SHADOW_MATCHING
            SwapWords(&entry->size, 4);
            SwapWords(&entry->offset, 4);
            SwapWords(&entry->flags, 4);
            /* From here on, the offset is an address. */
            u8 *archive = reinterpret_cast<u8 *>(file->m_header);
            entry->offset = reinterpret_cast<std::uintptr_t>(archive + entry->offset);
#else
            entry->size = ReadArchiveWord(&entry->size);
            entry->offset = ReadArchiveWord(&entry->offset);
            entry->flags = ReadArchiveWord(&entry->flags);
#endif
        }
    }
}

bool TOneFile::LoadOneFileAsync(const char *name, void (*callback)(void *user), void *user,
                                void *buffer, u32 size) {
    if (m_loading) {
        return false;
    }
    ReleaseOneFile();
    FileRequest request;
    request.path = name;
    request.data = buffer;
    request.size = size;
    request.callback = OnFileRead;
    request.userData = this;
    //! @bug Enqueue copies the unset sixth word (USA 0x800455A0).
    /* Matching workaround: the release builds store only five words. Clear the last word in
     * portable builds. Revisit if an earlier store is found. */
#ifndef SHADOW_MATCHING
    request.field_0x14 = 0;
#endif
    m_callback = callback;
    m_user = user;
    if (FileManager::Instance()->LoadAsync(&request, READ_PRIORITY_NORMAL)) {
        m_loading = true;
        return true;
    }
    return false;
}

/* LoadOneFileAsync's callback for the file manager. */
static void OnFileRead(FileRequest *request) {
    TOneFile *file = static_cast<TOneFile *>(request->userData);
    if (request->data) {
        file->SetOneFile(request->data, request->size);
        if (file->m_callback) {
            file->m_callback(file->m_user);
        }
    } else {
        //! @bug LoadOneFileAsync has released the archive, so ConvertHeader gets a null m_header.
        ConvertHeader(file);
    }
    file->m_loading = false;
}

bool TOneFile::ReleaseOneFile() {
    if (Exist()) {
        if (m_file.start) {
            if (m_heap) {
                m_heap->Free(m_file.start);
            } else {
                FreeMemory(m_file.start);
            }
            memset(&m_file, 0, sizeof(m_file));
        } else {
            void *buffer = m_data.start;
            if (m_heap) {
                m_heap->Free(buffer);
            } else {
                FreeMemory(buffer);
            }
        }
        m_header = NULL;
        m_data.start = NULL;
        m_name[0] = '\0';
        return true;
    }
    return false;
}

bool TOneFile::Exist() const {
    if (m_file.start) {
        return true;
    }
    return m_name[0] != '\0';
}

bool TOneFile::SetOneFile(void *buffer, u32 size) {
    ReleaseOneFile();
    m_file.start = static_cast<RwUInt8 *>(buffer);
    m_file.length = size;
    /* The size is not checked: the file has to be at least as long as the chunk header. */
    buffer = static_cast<RwUInt8 *>(buffer) + rwCHUNKHEADERSIZE;
    m_data.start = static_cast<RwUInt8 *>(buffer);
    m_data.length = size - rwCHUNKHEADERSIZE;
    m_header = reinterpret_cast<OneFileHeader *>(m_data.start);
    ConvertHeader(this);
    return true;
}

OneFileEntry *TOneFile::GetEntry(int index) const {
    if (Exist() == false) {
        return NULL;
    }
    if (index < FIRST_FILE) {
        return NULL;
    }
    if (index >= m_header->entryCount + FIRST_FILE) {
        return NULL;
    }
    return &m_header->entries[index];
}

int TOneFile::CheckFileID(const char *name) const {
    if (Exist() == false) {
        return -1;
    }
    if (!name) {
        return -1;
    }
    /* The copy has no terminator when the name is longer. */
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

    for (int i = FIRST_FILE; i < m_header->entryCount + FIRST_FILE; i++) {
        OneFileEntry *entry = GetEntry(i);
        if (!entry) {
            break;
        }
        if (strcmp(entry->name, upper) == 0) {
            return i;
        }
    }
    return -1;
}

int TOneFile::SearchFileID(const char *substring, int start) const {
    if (Exist() == false) {
        return -1;
    }
    if (!substring) {
        return -1;
    }

    for (int i = start; i < m_header->entryCount + FIRST_FILE; i++) {
        OneFileEntry *entry = GetEntry(i);
        if (!entry) {
            break;
        }
        if (strstr(entry->name, substring)) {
            return i;
        }
    }
    return -1;
}

/* Returns the address of a file's contents.
 * Matching workaround: the game has the address in the entry's 32-bit offset. Portable builds keep
 * the offset and add the base here. A shared local in OpenData adds an instruction. Revisit if the
 * original entry accessors are identified. */
static inline u8 *GetContents(const TOneFile *archive, const OneFileEntry *entry) {
#ifdef SHADOW_MATCHING
    return reinterpret_cast<u8 *>(entry->offset);
#else
    return reinterpret_cast<u8 *>(archive->m_header) + entry->offset;
#endif
}

u32 TOneFile::OpenData(int index, void *buffer, ExpandCallback callback, void *user) const {
    u32 result = 0;
    if (Exist() == false) {
        return 0;
    }
    OneFileEntry *entry = GetEntry(index);
    if (entry) {
        if (entry->flags & 1) {
            if (callback) {
                TExpandBG::fn_803591B8();
                TExpandBG *bg = new TExpandBG(GetContents(this, entry), static_cast<u8 *>(buffer),
                                              callback, user);
                bg->Resume();
            } else {
                result = Expand2(GetContents(this, entry), buffer);
            }
        } else {
            memcpy(buffer, GetContents(this, entry), entry->size);
            if (callback) {
                CreateOneFileNotice(callback, entry->size, user);
            }
            return entry->size;
        }
    }
    return result;
}

void *TOneFile::OneFileLoadData(unsigned int index, OneFileCallback callback, void *user) {
    TOneFileAsync<void> *task =
        new TOneFileAsync<void>(g_oneFileTaskParent, this, index, callback, user);
    if (callback) {
        return NULL;
    }
    void *result;
    while (task->Step(&result) == false) {
    }
    return result;
}

RwTexDictionary *TOneFile::OneFileLoadTextureDictionay(unsigned int index, OneFileCallback callback,
                                                       void *user) {
    TOneFileAsync<RwTexDictionary> *task =
        new TOneFileAsync<RwTexDictionary>(g_oneFileTaskParent, this, index, callback, user);
    if (callback) {
        return NULL;
    }
    RwTexDictionary *result;
    while (task->Step(&result) == false) {
    }
    return result;
}

RpClump *TOneFile::OneFileLoadClump(unsigned int index, OneFileCallback callback, void *user) {
    TOneFileAsync<RpClump> *task =
        new TOneFileAsync<RpClump>(g_oneFileTaskParent, this, index, callback, user);
    if (callback) {
        return NULL;
    }
    RpClump *result;
    while (task->Step(&result) == false) {
    }
    return result;
}

RtDict *TOneFile::OneFileLoadUVAnim(unsigned int index, OneFileCallback callback, void *user) {
    TOneFileAsync<RtDict> *task =
        new TOneFileAsync<RtDict>(g_oneFileTaskParent, this, index, callback, user);
    if (callback) {
        return NULL;
    }
    RtDict *result;
    while (task->Step(&result) == false) {
    }
    return result;
}

RpWorld *TOneFile::OneFileLoadWorld(unsigned int index, OneFileCallback callback, void *user) {
    TOneFileAsync<RpWorld> *task =
        new TOneFileAsync<RpWorld>(g_oneFileTaskParent, this, index, callback, user);
    if (callback) {
        return NULL;
    }
    RpWorld *result;
    while (task->Step(&result) == false) {
    }
    return result;
}

RpDMorphAnimation *TOneFile::OneFileLoadDeltaMorph(unsigned int index, OneFileCallback callback,
                                                   void *user) {
    TOneFileAsync<RpDMorphAnimation> *task =
        new TOneFileAsync<RpDMorphAnimation>(g_oneFileTaskParent, this, index, callback, user);
    if (callback) {
        return NULL;
    }
    RpDMorphAnimation *result;
    while (task->Step(&result) == false) {
    }
    return result;
}

static void CreateOneFileNotice(ExpandCallback callback, int size, void *user) {
    new TOneFileNotice(g_oneFileTaskParent, callback, size, user);
}

TOneFileNotice::TOneFileNotice(Task *parent, ExpandCallback callback, int size, void *user)
    : Task(parent), m_callback(callback), m_size(size), m_user(user) {
    m_name = "TOneFileNoice";
    SetUpdateWhilePaused();
}

void TOneFileNotice::Update(float) {
    m_callback(m_size, m_user);
    Finish();
}

TOneFileNotice::~TOneFileNotice() {}
