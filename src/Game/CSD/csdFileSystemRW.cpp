/* RenderWare file access for Chao::CSD (file name inferred). */
#include "Game/CSD/CFileSystemRW.h"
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
    RtFile *file = static_cast<RtFile *>(fn_8047A178(fullPath, "rb"));
    if (file != NULL) {
        u32 length = file->length.supportValue;
        fn_8047A388(file);
        return length;
    }
    return 0;
}

int CFileSystemRW::ReadFile(void *buffer, const char *path) {
    u32 size = GetFileSize(path);
    char fullPath[256];

    strcpy(fullPath, s_rootDirectory);
    strcat(fullPath, path);
    RtFile *file = static_cast<RtFile *>(fn_8047A178(fullPath, "rb"));
    if (file != NULL) {
        fn_8047A3E0(buffer, size, 1, file);
        fn_8047A388(file);
        return 1;
    }
    return 0;
}

} // namespace CSD
} // namespace Chao
