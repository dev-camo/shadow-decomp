/* FileManager: synchronous reads, directory listings and the queueing of background reads
 * (Game/TBGReadManager.cpp). The functions are defined in reverse address order because the
 * compiler emits them in reverse definition order. */
#include "Game/FileManager.h"
#include "Game/AllocateMemory.h"
#include "Game/TBGReadManager.h"
#include "Game/RsFramework.h"
#include "rw/rtfsyst.h"
#include "rw/rwcore.h"
#include <cstring>
#include <dolphin/dvd.h>

/* The capacity, in entries, of ReadDirectory's temporary array (variable name inferred). */
static int s_maxDirEntries = 0x500;

FileManager::FileManager() {
    m_exists = Exists;
}

FileManager::~FileManager() {}

void FileManager::Init(Task *parent) {
    m_parent = parent;
    new TBGReadManager();
}

u32 FileManager::Read(RtFile *file, void **buffer, u32 bufferSize, int chunkSize) {
    if (file != NULL) {
        if (*buffer == NULL) {
            *buffer = AllocateMemory(static_cast<u32>(file->length.supportValue), HEAP_ETC);
        }

        u32 total;
        if (chunkSize != 0) {
            int remaining = static_cast<int>(file->length.supportValue);
            total = 0;
            u8 *out = static_cast<u8 *>(*buffer);
            while (remaining != 0) {
                if (remaining > chunkSize) {
                    total += chunkSize * RwFread(out, chunkSize, 1, file);
                    remaining -= chunkSize;
                    out += chunkSize;
                } else {
                    total += ((remaining + 31) & ~31) * RwFread(out, remaining, 1, file);
                    remaining = 0;
                }
            }
        } else {
            total =
                file->length.supportValue * RwFread(*buffer, file->length.supportValue, 1, file);
        }
        return total;
    }
    return 0;
}

void *FileManager::Load(const char *path, u32 *size) {
    RtFile *file;
    void *buffer = NULL;
    file = static_cast<RtFile *>(RsFopen(path, "rb"));
    if (file != NULL) {
        u32 bytes = Read(file, &buffer, 0, 0);
        if (size != NULL) {
            *size = bytes;
        }
        RwFclose(file);
    }
    return buffer;
}

bool FileManager::LoadAsync(FileRequest *request, ReadPriority queue) {
    if (m_exists(request->path)) {
        return TBGReadManager::Enqueue(request, queue);
    }
    return false;
}

RwStream *FileManager::OpenStream(const char *path) {
    char *fullPath = RsPathnameCreate(path);
    RwStream *stream = RwStreamOpen(rwSTREAMFILENAME, rwSTREAMREAD, fullPath);
    RsPathnameDestroy(fullPath);
    return stream;
}

int FileManager::ReadDirectory(DirectoryEntry **outEntries, const char *dirPath,
                               const char *filter) {
    DVDDir dir;
    DVDDirEntry dirEntry;
    DVDFileInfo info;
    DirectoryEntry *entry;
    DirectoryEntry *entries;
    int count;
    u32 size;

    if (DVDOpenDir(dirPath, &dir)) {
        entries = static_cast<DirectoryEntry *>(
            AllocateMemory(s_maxDirEntries * sizeof(DirectoryEntry), HEAP_ETC));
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
        size = count * sizeof(DirectoryEntry);
        *outEntries = static_cast<DirectoryEntry *>(AllocateMemory(size, HEAP_ETC));
        memcpy(*outEntries, entries, size);
        FreeMemory(entries);
        return count;
    }
    *outEntries = NULL;
    return 0;
}

bool FileManager::Exists(const char *path) {
    return RwFexist(path);
}

u32 FileManager::GetFileSize(const char *path) {
    RtFile *file = static_cast<RtFile *>(RsFopen(path, "rb"));
    if (file != NULL) {
        u32 size = static_cast<u32>(file->length.supportValue);
        RwFclose(file);
        return size;
    }
    return 0;
}
