/* csdmMotionPalette.cpp (original name from the library's allocation calls): the palette of a
 * scene's runtime entries as an object (csdm.h). Function names are inferred.
 * Definitions are in reverse address order (deferred inlining emits the last definition first).
 * The allocations pass the original's line numbers (see csdBase.h). */
#include "Game/CSD/csdm.h"
#include <new>

namespace Chao {
namespace CSD {

/* Releases a palette's block: its entries, then the block itself. */
static void ReleasePaletteBlock(unsigned char *block) {
    ReleasePalette(reinterpret_cast<MotionPalette *>(block));
    if (block != NULL) {
        Free(block);
    }
}

CMotionPalette::CMotionPalette(const Scene *scene, const FontCollection *fonts) {
    u32 size = GetPaletteSize(scene);

    m_data = static_cast<MotionPalette *>(Alloc(size, __FILE__, 55));
    m_ref.Reset(reinterpret_cast<unsigned char *>(m_data),
                RCPtr<unsigned char>::FunctionRelease(ReleasePaletteBlock));
    InitPalette(m_data, scene, fonts);
}

CMotionPattern *CMotionPalette::GetPattern(void *memory, const NodeEntry &element) {
    MotionPattern *entry = &m_data->layers[element.layer].entries[element.element];

    return ::new (memory) CMotionPattern(entry, m_ref);
}

void CMotionPalette::Rebuild(const CResourceBase<Scene> &scene,
                             const CResourceBase<FontCollection> &fonts) {
    MotionPalette *palette = GetData();

    if (palette->matrixPool != NULL) {
        Free(palette->matrixPool);
        palette->matrixPool = NULL;
    }

    int matrixCount = CountPaletteMatrices(palette, scene.GetData());
    if (matrixCount > 0) {
        palette->matrixPool =
            static_cast<MatrixValue *>(Alloc(matrixCount * sizeof(MatrixValue), __FILE__, 100));
    }
    SetMatrixPool(palette->matrixPool, matrixCount);
    BuildPalette(palette, scene.GetData(), fonts.GetData());
    ClearMatrixPool();
}

} // namespace CSD
} // namespace Chao
