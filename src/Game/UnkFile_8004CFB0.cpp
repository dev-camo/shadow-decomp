/* UnkFile_8004CFB0 (placeholder name; USA .text 0x8004C850..0x8004D034). Loads, parses, and
 * releases ".one" archive files. Definitions are in reverse address order because the C++
 * compiler emits them in reverse definition order.
 *
 * NonMatching: 10/12 functions, .rodata ("One Ver %f") and .sdata2 (0.59f) match 100% in all three
 * regions; fn_8004C850 (91.67%) and fn_8004C910 (97.14%) have identical instructions, registers and
 * relocations, differing only in the order of the first block's instructions (5 differing words at
 * 0x0C..0x1C in fn_8004C850 and 3 at 0x0C..0x14 in fn_8004C910: the original hoists lwz r0,
 * 0x2c(r3) above stmw and, in fn_8004C850, places mr r29, r4 after cmplwi). In addition, .rodata
 * starts at 4-byte-aligned 0x804ABC54 (inside the .rodata of the surrounding code, between the
 * "TOneFileNoice" and "TOneFileAsync<void>" strings), so linking this sub-unit separately pads
 * .rodata to 8 bytes. */
#include "Game/UnkFile_8004CFB0.h"
#include "Game/Heap.h"
#include "Game/UnkArchive_8004CA28.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/fn_80043C58.h"
#include "rw/rwcore.h"
#include <cstdint>
#include <cstdio>
#include <cstring>

extern "C" {
void fn_8004CD10(UnkFile_8004CFB0 *file);
void fn_8004CC00(UnkFileRequest_80045044 *request);
bool fn_8004CB20(UnkFile_8004CFB0 *file);
bool fn_8004CA98(UnkFile_8004CFB0 *file, void *buffer, u32 size);
}

/* Matching workaround: inferred inline helper (name inferred). Its body is the whole of
 * fn_8004CAF8 and is expanded again in fn_8004C850, fn_8004C910, fn_8004CA28, fn_8004CB20 and
 * fn_8004CDF4. */
static inline bool IsLoaded(UnkFile_8004CFB0 *file) {
    if (file->m_asyncBuf.ptr != NULL) {
        return true;
    }
    return file->field_0x0[0] != '\0';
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
        if (IsLoaded(file)) {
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
    RwStream *stream = fn_800371D8()->OpenStream(name);
    if (stream == NULL) {
        return false;
    }
    /* Unchecked: fn_8047D94C's return value is ignored; on allocation failure the stream is not
     * closed; strcpy into the 0x2C-byte field_0x0 does not check length. */
    RwChunkHeaderInfo chunk;
    fn_8047D94C(stream, &chunk);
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
    chunk.length = fn_80480D4C(stream, buffer, chunk.length);
    fn_8048124C(stream, NULL);
    strcpy(file->field_0x0, name);
    file->m_data.ptr = buffer;
    file->m_data.size = chunk.length;
    file->m_header = static_cast<UnkArchiveHeader_8004CFB0 *>(file->m_data.ptr);
    fn_8004CD10(file);
    return true;
}

extern "C" void fn_8004CD10(UnkFile_8004CFB0 *file) {
    float version;
    /* Unchecked: ignores sscanf's return value, leaving version uninitialized if parsing fails. */
    sscanf(reinterpret_cast<const char *>(file->m_header), "One Ver %f", &version);
    fn_80043D0C(&file->m_header->m_entryCount, 4);
    for (int i = 0; i < file->m_header->m_entryCount + 2; i++) {
        UnkArchiveEntry_8004CA28 *entry = fn_8004CA28(file, i);
        if (entry != NULL) {
            if (version <= 0.59f) {
                UnkArchiveEntryOld_8004CA28 *old =
                    reinterpret_cast<UnkArchiveEntryOld_8004CA28 *>(entry);
                entry->field_0x34 = old->words[2];
                entry->field_0x30 = old->words[1];
                entry->field_0x2C = old->words[0];
            }
            fn_80043D0C(&entry->field_0x2C, 4);
            fn_80043D0C(&entry->field_0x30, 4);
            fn_80043D0C(&entry->field_0x34, 4);
            /* Turns the 32-bit file offset into a pointer in place (assumes 32-bit pointers). */
            entry->field_0x30 =
                reinterpret_cast<std::uintptr_t>(file->m_header) + entry->field_0x30;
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
    file->m_callback = callback;
    file->m_user = user;
    if (fn_800371D8()->LoadAsync(&request, 1)) {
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
    if (IsLoaded(file)) {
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

extern "C" bool fn_8004CAF8(UnkFile_8004CFB0 *file) {
    return IsLoaded(file);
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

extern "C" UnkArchiveEntry_8004CA28 *fn_8004CA28(UnkFile_8004CFB0 *archive, int index) {
    if (!IsLoaded(archive)) {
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

extern "C" int fn_8004C910(UnkFile_8004CFB0 *file, const char *name) {
    if (!IsLoaded(file)) {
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

extern "C" int fn_8004C850(UnkFile_8004CFB0 *file, const char *substring, int start) {
    if (!IsLoaded(file)) {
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
