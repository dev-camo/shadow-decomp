/* RenderWare file access for Chao::CSD (file name inferred). */
#include "Game/CSD/csdFileSystemRW.h"
#include "rw/rtfsyst.h"
#include <cstring>

namespace Chao {
namespace CSD {

/* The directory file names are relative to; it is never changed. */
static char s_rootDirectory[256] = "";

u32 CFileSystemRW::GetFileSize(const char *path) {
    char fullPath[256];

    strcpy(fullPath, s_rootDirectory);
    strcat(fullPath, path);
    RtFile *file = static_cast<RtFile *>(RwFopen(fullPath, "rb"));
    if (file != NULL) {
        u32 length = file->length.supportValue;
        RwFclose(file);
        return length;
    }
    return 0;
}

int CFileSystemRW::ReadFile(void *buffer, const char *path) {
    u32 size = GetFileSize(path);
    char fullPath[256];

    strcpy(fullPath, s_rootDirectory);
    strcat(fullPath, path);
    RtFile *file = static_cast<RtFile *>(RwFopen(fullPath, "rb"));
    if (file != NULL) {
        RwFread(buffer, size, 1, file);
        RwFclose(file);
        return 1;
    }
    return 0;
}

} // namespace CSD
} // namespace Chao
