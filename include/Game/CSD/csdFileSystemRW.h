#ifndef GAME_CSD_CSDFILESYSTEMRW_H
#define GAME_CSD_CSDFILESYSTEMRW_H

#include "Game/CSD/csdFileSystem.h"

namespace Chao {
namespace CSD {

/* The RenderWare implementation of the library's file interface. It reads files through
 * RenderWare's file functions, with their names prefixed by s_rootDirectory. */
class CFileSystemRW : public CFileSystem {
  public:
    virtual u32 GetFileSize(const char *path);
    virtual int ReadFile(void *buffer, const char *path);
    virtual ~CFileSystemRW() {}
};

} // namespace CSD
} // namespace Chao

#endif
