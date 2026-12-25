#ifndef GAME_EFFECTSCREENCOLORRW3_H
#define GAME_EFFECTSCREENCOLORRW3_H

#include "Game/EffectManagerRW3.h"
#include "Game/EffectScreenParamsRW3.h"
#include "rw/rwcore.h"
#include "layout_check.h"

namespace Effect {
namespace RW3 {

/* ScreenColor screen effect (E3 2005 prototype (G9SJ8P) variable-editor group "ScreenColor"; C++
 * class, method and member names inferred from use and EffectDrawScreenColorTask). */
struct ScreenColor {
    ScreenColor(EffectManagerRW3 *manager, const ScreenColorParam *parameters);
    ~ScreenColor() {
        if (m_ownedRaster != 0) {
            if (m_ownedRaster->parent != m_ownedRaster) {
                RwRasterDestroy(m_ownedRaster->parent);
            }
            RwRasterDestroy(m_ownedRaster);
            m_ownedRaster = 0;
        }
        m_raster = 0;
    }

    void Draw();
    ScreenColorParam GetParam();
    void SetParam(const ScreenColorParam &parameters);
    void SetParam(const ScreenColorParam *parameters);

    /* 0x00 */ ScreenColorParam m_parameters;
    /* 0x0C */ EffectManagerRW3 *m_manager;
    /* 0x10 */ RwRaster *m_raster;
    /* 0x14 */ RwRaster *m_ownedRaster;
    /* 0x18 */ RwIm2DVertex m_vertices[4];
};
CHECK_SIZEOF(ScreenColor, 0x78);

} // namespace RW3
} // namespace Effect

#endif
