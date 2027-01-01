#ifndef GAME_EFFECT_EFFECTGLOBALLENSFLARERW3_H
#define GAME_EFFECT_EFFECTGLOBALLENSFLARERW3_H

#include "Game/Effect/EffectManagerRW3.h"
#include "Game/Effect/EffectScreenParamsRW3.h"
#include "rw/rwcore.h"
#include "layout_check.h"

namespace Effect {
namespace RW3 {

/* GlobalLensFlare sprite entry (E3 2005 prototype (G9SJ8P) variable-editor subgroup "Each Param":
 * Height, Width, Ratio, R, G, B, A, Glare; C++ type name and remaining members inferred from
 * use). */
struct GlobalLensFlareItem {
    /* 0x00 */ const char *m_name;
    /* 0x04 */ short m_height;
    /* 0x06 */ short m_width;
    /* 0x08 */ float m_ratio;
    /* 0x0C */ float m_u[2];
    /* 0x14 */ float m_v[2];
    /* 0x1C */ RwRGBA m_color;
    /* 0x20 */ bool m_glare;
};
CHECK_SIZEOF(GlobalLensFlareItem, 0x24);

/* GlobalLensFlare screen effect (E3 variable-editor group "GlobalLensFlare"; C++ class, method
 * and member names inferred from use and EffectDrawGlobalLensFlareTask). */
struct GlobalLensFlare {
    GlobalLensFlare(EffectManagerRW3 *manager, const GlobalLensFlareParam *parameters);
    ~GlobalLensFlare() {
        if (m_vertices) {
            delete[] m_vertices;
        }
        if (m_textures) {
            delete[] m_textures;
        }
    }
    void Draw(bool glare);
    void Update();
    void SetItems(RwTexDictionary *dictionary, GlobalLensFlareItem *items, int count);
    GlobalLensFlareParam GetParam();
    void SetParam(const GlobalLensFlareParam &parameters);
    void SetParam(const GlobalLensFlareParam *parameters);

    /* 0x00 */ EffectManagerRW3 *m_manager;
    /* 0x04 */ GlobalLensFlareParam m_parameters;
    /* 0x14 */ RwTexDictionary *m_dictionary;
    /* 0x18 */ GlobalLensFlareItem *m_items;
    /* 0x1C */ RwTexture **m_textures;
    /* 0x20 */ unsigned char field_0x20[4]; // Uninterpreted storage; no established reader/type.
    /* 0x24 */ int m_count;
    /* 0x28 */ RwIm2DVertex *m_vertices;
    /* 0x2C */ RwIm2DVertex m_quad[4];
    /* 0x8C */ bool m_sunCulled;
    /* 0x8D */ bool m_flareCulled;
};
CHECK_SIZEOF_GC(GlobalLensFlare, 0x90);
CHECK_SIZEOF_PS2(GlobalLensFlare, 0x140);

} // namespace RW3
} // namespace Effect

#endif
