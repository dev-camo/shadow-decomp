/* The file manager (UnkFileManager_800371D8): synchronous reads, directory listings and the
 * queueing of background reads (Game/TBGReadManager.cpp). The functions are defined in reverse
 * address order because the compiler emits them in reverse definition order. */
#include "Game/UnkFileManager_800371D8.h"
#include "Game/TBGReadManager.h"
#include "Game/UnkFilePath_80051810.h"
#include "Game/gcn.h"
#include "rw/rtfsyst.h"
#include "rw/rwcore.h"
#include <cstring>
#include <dolphin/dvd.h>

/* The capacity, in entries, of ReadDirectory's temporary array (variable name inferred). */
static int s_maxDirEntries = 0x500;

UnkFileManager_800371D8::UnkFileManager_800371D8() {
    m_exists = Exists;
}

UnkFileManager_800371D8::~UnkFileManager_800371D8() {}

void UnkFileManager_800371D8::Init(Task *parent) {
    m_parent = parent;
    new TBGReadManager();
}

u32 UnkFileManager_800371D8::Read(RtFile *file, void **buffer, u32 bufferSize, int chunkSize) {
    if (file != NULL) {
        if (*buffer == NULL) {
            *buffer = fn_80049B90(static_cast<u32>(file->length.supportValue), 2);
        }

        u32 total;
        if (chunkSize != 0) {
            int remaining = static_cast<int>(file->length.supportValue);
            total = 0;
            u8 *out = static_cast<u8 *>(*buffer);
            while (remaining != 0) {
                if (remaining > chunkSize) {
                    total += chunkSize * fn_8047A3E0(out, chunkSize, 1, file);
                    remaining -= chunkSize;
                    out += chunkSize;
                } else {
                    total += ((remaining + 31) & ~31) * fn_8047A3E0(out, remaining, 1, file);
                    remaining = 0;
                }
            }
        } else {
            total = file->length.supportValue *
                    fn_8047A3E0(*buffer, file->length.supportValue, 1, file);
        }
        return total;
    }
    return 0;
}

void *UnkFileManager_800371D8::Load(const char *path, u32 *size) {
    RtFile *file;
    void *buffer = NULL;
    file = static_cast<RtFile *>(fn_800513E0(path, "rb"));
    if (file != NULL) {
        u32 bytes = Read(file, &buffer, 0, 0);
        if (size != NULL) {
            *size = bytes;
        }
        fn_8047A388(file);
    }
    return buffer;
}

bool UnkFileManager_800371D8::LoadAsync(UnkFileRequest_80045044 *request, int queue) {
    if (m_exists(request->path)) {
        return TBGReadManager::Enqueue(request, queue);
    }
    return false;
}

RwStream *UnkFileManager_800371D8::OpenStream(const char *path) {
    char *fullPath = fn_80051810(path);
    RwStream *stream = RwStreamOpen(rwSTREAMFILENAME, rwSTREAMREAD, fullPath);
    fn_80051830(fullPath);
    return stream;
}

int UnkFileManager_800371D8::ReadDirectory(UnkDirEntry_80044EAC **outEntries, const char *dirPath,
                                           const char *filter) {
    DVDDir dir;
    DVDDirEntry dirEntry;
    DVDFileInfo info;
    UnkDirEntry_80044EAC *entry;
    UnkDirEntry_80044EAC *entries;
    int count;
    u32 size;

    if (DVDOpenDir(dirPath, &dir)) {
        entries = static_cast<UnkDirEntry_80044EAC *>(
            fn_80049B90(s_maxDirEntries * sizeof(UnkDirEntry_80044EAC), 2));
        count = 0;
        while (DVDReadDir(&dir, &dirEntry)) {
            if (filter != NULL && strstr(dirEntry.name, filter) == NULL) {
                continue;
            }
            entry = &entries[count];
            strcpy(entry->name, dirEntry.name);
            if (dirEntry.isDir) {
                entry->flags = 1;
                entry->size = -1;
            } else {
                entry->flags = 2;
                if (DVDOpen(entry->name, &info)) {
                    entry->size = info.length;
                    DVDClose(&info);
                } else {
                    entry->size = -1;
                }
            }
            count++;
        }
        size = count * sizeof(UnkDirEntry_80044EAC);
        *outEntries = static_cast<UnkDirEntry_80044EAC *>(fn_80049B90(size, 2));
        memcpy(*outEntries, entries, size);
        fn_80049B34(entries);
        return count;
    }
    *outEntries = NULL;
    return 0;
}

bool UnkFileManager_800371D8::Exists(const char *path) {
    return fn_8047A67C(path);
}

u32 UnkFileManager_800371D8::GetFileSize(const char *path) {
    RtFile *file = static_cast<RtFile *>(fn_800513E0(path, "rb"));
    if (file != NULL) {
        u32 size = static_cast<u32>(file->length.supportValue);
        fn_8047A388(file);
        return size;
    }
    return 0;
}
