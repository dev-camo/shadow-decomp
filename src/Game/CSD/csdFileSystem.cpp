/* The Chao::CSD library's current file system and the directory its file names are relative to. The
 * file name is inferred from the class CFileSystem. Definitions are in reverse address order
 * (deferred inlining emits the last definition first). */
#include "Game/CSD/csdFileSystem.h"
#include <cstdio>
#include <cstring>

namespace Chao {
namespace CSD {

static CFileSystem *s_pFileSystem;

CFileSystem *SetFileSystem(CFileSystem *fileSystem) {
    if (fileSystem != NULL) {
        CFileSystem *previous = s_pFileSystem;
        s_pFileSystem = fileSystem;
        return previous;
    }
    return s_pFileSystem;
}

u32 GetFileSize(const char *name) {
    return s_pFileSystem->GetFileSizeInDirectory(name);
}

int ReadFile(void *buffer, const char *name) {
    return s_pFileSystem->ReadFileInDirectory(buffer, name);
}

void CFileSystem::JoinPath(char *path, const char *name) {
    if (m_directory != "") {
        sprintf(path, "%s/%s", GetDirectory(), name);
    } else {
        strcpy(path, name);
    }
}

u32 CFileSystem::GetFileSizeInDirectory(const char *name) {
    char path[512];
    JoinPath(path, name);
    return GetFileSize(path);
}

int CFileSystem::ReadFileInDirectory(void *buffer, const char *name) {
    char path[512];
    JoinPath(path, name);
    return ReadFile(buffer, path);
}

void CFileSystem::SetDirectory(const char *directory) {
    char path[512];
    strcpy(path, directory);
    switch (path[strlen(path) - 1]) {
    case '/':
    case '\\':
        path[strlen(path) - 1] = '\0';
        break;
    }
    m_directory = path;
}

char *CFileSystem::GetDirectory(char *buffer, size_t size) {
    return strncpy(buffer, GetDirectory(), size);
}

void SetDirectory(const char *directory) {
    s_pFileSystem->SetDirectory(directory);
}

char *GetDirectory(char *buffer, size_t size) {
    return s_pFileSystem->GetDirectory(buffer, size);
}

} // namespace CSD
} // namespace Chao
