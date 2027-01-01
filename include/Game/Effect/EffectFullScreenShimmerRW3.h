#ifndef GAME_EFFECT_EFFECTFULLSCREENSHIMMERRW3_H
#define GAME_EFFECT_EFFECTFULLSCREENSHIMMERRW3_H

#include "Game/Effect/EffectManagerRW3.h"
#include "Game/Effect/EffectScreenParamsRW3.h"
#include "rw/rwcore.h"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Effect {
namespace RW3 {

/* Grid vertex for FullScreenShimmer; weight zeroes displacement on the border (name inferred). */
struct ShimmerGridPoint {
    /* 0x00 */ float x;
    /* 0x04 */ float y;
    /* 0x08 */ float weight;
};
CHECK_SIZEOF(ShimmerGridPoint, 0xC);

/* FullScreenShimmer screen effect (E3 2005 prototype (G9SJ8P) variable-editor group
 * "FullScreenShimmer"; C++ class, method and member names inferred from use and
 * EffectDrawFullScreenShimmerTask). */
struct FullScreenShimmer {
    FullScreenShimmer(EffectManagerRW3 *manager, const FullScreenShimmerParam *parameters);
    ~FullScreenShimmer();

    void Draw();
    void Update(float deltaTime);
    void LayoutGrid();
    void AllocateGrid();
    /* Expanded in the destructor and twice in AllocateGrid. The RC1 prototype (disc ID GUPP8P) has
     * the same code as a function at 0x80432D7C (name inferred). */
    void ReleaseGrid();
    FullScreenShimmerParam GetParam();
    void SetParam(const FullScreenShimmerParam &parameters);
    void SetParam(const FullScreenShimmerParam *parameters);

    /* 0x00 */ EffectManagerRW3 *m_manager;
    /* 0x04 */ RwRaster *m_raster;
    /* 0x08 */ RwRaster *m_ownedRaster;
    /* 0x0C */ FullScreenShimmerParam m_parameters;
    /* 0x44 */ RwIm2DVertex m_quad[4];
    /* 0xA4 */ RwIm2DVertex *m_dynamicVertices;
    /* 0xA8 */ ShimmerGridPoint *m_grid;
    /* 0xAC */ float *m_rowOffsets;
    /* 0xB0 */ float *m_columnOffsets;
    /* 0xB4 */ int m_vertexCount;
    /* 0xB8 */ int m_gridCount;
    /* 0xBC */ float m_phaseW; // Wrapped by m_parameters.m_width.m_cycle; drives m_rowOffsets.
    /* 0xC0 */ float m_phaseH; // Wrapped by m_parameters.m_height.m_cycle; drives m_columnOffsets.
    /* 0xC4 */ int m_baseWidth;
    /* 0xC8 */ int m_baseHeight;
    /* The size LayoutGrid last laid out the grid for. s32 (signed long on GameCube, 32-bit int in
     * the PS2 release (SLUS-21261), 0x5CDB80 and 0x5CDB8C): on GameCube Draw compares it with
     * RwRect's int width and then loads that width again to store it here (USA (GUPE8P)
     * 0x80435C4C); two ints would share one load. */
    /* 0xCC */ s32 m_gridWidth;
    /* 0xD0 */ s32 m_gridHeight;
};
CHECK_SIZEOF_GC(FullScreenShimmer, 0xD4);
CHECK_SIZEOF_PS2(FullScreenShimmer, 0x180);

} // namespace RW3
} // namespace Effect

#endif
