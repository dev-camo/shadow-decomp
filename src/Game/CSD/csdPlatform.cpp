/* The Chao::CSD platform hooks: the current CPlatform, its Begin/End nesting, the message functions
 * built on its Print, and the tags of the platform's project files. The file name is inferred from
 * the class. Definitions are in reverse address order (deferred inlining emits the last definition
 * first). */
#include "Game/CSD/csdBase.h"
#include "Game/CSD/csdChunkTags.h"
#include "Game/CSD/csdPlatform.h"
#include <cstdarg>
#include <cstdio>

/* That the tags belong to this file is inferred. They lie directly in front of s_pPlatform in USA
 * (GUPE8P) and in the PS2 release (SLUS-21261, 0x893890), where the variables of InitLibraryRW
 * separate them from those of the file before. */
u32 g_csdFileHeaderTag;
u32 g_csdTextureListChunkTag;
u32 g_csdObjectChunkTag;
u32 g_csdMotionChunkTag;
u32 g_csdMorphMotionChunkTag;
u32 g_csdCameraMotionChunkTag;
u32 g_csdLightMotionChunkTag;
u32 g_csdMaterialMotionChunkTag;
u32 g_csdLightChunkTag;
u32 g_csdCameraChunkTag;
u32 g_csdMorphTargetChunkTag;
u32 g_csdNodeNameChunkTag;
u32 g_csdOffsetListChunkTag;
u32 g_csdEndChunkTag;

namespace Chao {
namespace CSD {

static CPlatform *s_pPlatform;

void SetPlatform(CPlatform *platform) {
    s_pPlatform = platform;
}

CPlatform *GetPlatform() {
    return s_pPlatform;
}

void CPlatform::Begin() {
    if (m_beginCount == 0) {
        OnBegin();
    }
    m_beginCount++;
}

void CPlatform::End() {
    m_beginCount--;
    if (m_beginCount == 0) {
        OnEnd();
    }
}

void PrintError(const char *format, ...) {
    char message[256];
    va_list args;

    va_start(args, format);
    vsnprintf(message, sizeof(message), format, args);
    va_end(args);
    s_pPlatform->Print(message);
}

void PrintFatalError(const char *format, ...) {
    char message[256];
    va_list args;

    va_start(args, format);
    vsnprintf(message, sizeof(message), format, args);
    va_end(args);
    s_pPlatform->Print(message);
    for (;;) {
    }
}

/* Called by TCsdSystem's destructor when shutting the library down (name and behaviour
 * inferred). */
void TermLibraryRW() {
    TermLibrary();
}

} // namespace CSD
} // namespace Chao
