#ifndef GAME_EFFECT_EFFECTVOLUMESHADOWRW3_H
#define GAME_EFFECT_EFFECTVOLUMESHADOWRW3_H

#include "Game/Effect/EffectManagerRW3.h"
#include "rw/rpworld.h"
#include "layout_check.h"

namespace Effect {
namespace RW3 {

/* VolumeShadow screen effect (accessed prefix only; E3 2005 prototype (G9SJ8P) variable-editor
 * group "VolumeShadow" and field "Debug" at 0x78, plus "VolumeShadow(General)" labels "Add" and
 * "Overlap Max" for the composition parameters; C++ type, method and remaining member names
 * inferred from use). Uninterpreted bytes keep offset placeholder names. */
struct VolumeShadow {
    /* Draws clump through the front-face and back-face passes and then calls EndPass. */
    void Draw(RpClump *clump, bool add, int overlapMax, const RwRGBA &color);
    /* Composes the shadow into the framebuffer: scales the shadow raster up for overlapMax
     * (unless m_debug is set), then adds it when add or m_debug is true and subtracts it
     * otherwise. */
    void EndPass(bool add, int overlapMax, const RwRGBA &color);
    /* Expanded in Draw, between its two calls that draw the clump. The RC1 prototype (disc ID
     * GUPP8P) has the same code as a function at 0x80433C1C, which
     * EffectManagerRW3::SwitchVolumeShadowPass calls too (name inferred). */
    void BeginBackFacePass();
    void BeginFrontFacePass();

    /* 0x00 */ unsigned char field_0x0[4];
    /* 0x04 */ RwCamera *m_camera;
    /* 0x08 */ RwIm2DVertex m_vertices[4];
    /* 0x68 */ RwRaster *m_shadowRaster;
    /* 0x6C */ unsigned char field_0x6C[4];
#ifndef PLATFORM_PS2
    /* 0x70 */ RwRaster *m_sceneRaster;
    /* 0x74 */ unsigned char field_0x74[4];
#endif
    /* 0x78 */ bool m_debug;
    /* 0x7C */ RwRaster *m_cameraRaster;
    /* 0x80 */ RwBool m_vertexAlpha;
    /* 0x84 */ RwBool m_zTest;
    /* 0x88 */ RwBool m_zWrite;
    /* 0x8C */ RwBool m_fog;
    /* 0x90 */ RwInt32 m_srcBlend;
    /* 0x94 */ RwInt32 m_dstBlend;
    /* 0x98 */ RwInt32 m_filter;
    /* 0x9C */ RwInt32 m_shadeMode;
    /* 0xA0 */ RwInt32 m_cullMode;
};
CHECK_SIZEOF_GC(VolumeShadow, 0xA4);
/* In the PS2 release (SLUS_212.61), VolumeShadow omits m_sceneRaster and field_0x74:
 * m_shadowRaster is at 0x110 (0x5C8D54), m_debug at 0x118 (0x5C8230), m_cameraRaster at 0x11C
 * (0x5C8A24), and the saved render states run from 0x120 to 0x140 (0x5C8A30..0x5C8AB0). */
CHECK_OFFSETOF_PS2(VolumeShadow, m_shadowRaster, 0x110);
CHECK_OFFSETOF_PS2(VolumeShadow, m_debug, 0x118);
CHECK_OFFSETOF_PS2(VolumeShadow, m_cameraRaster, 0x11C);
CHECK_OFFSETOF_PS2(VolumeShadow, m_cullMode, 0x140);

} // namespace RW3
} // namespace Effect

#endif
