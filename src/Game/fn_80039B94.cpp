/* Advances the UV animations of every material of a clump (USA (GUPE8P) 0x80039B94..0x80039CA0;
 * original file name unknown). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/fn_80038E84.h"
#include "rw/rpmatfx.h"
#include "rw/rpuvanim.h"
#include "rw/rpworld.h"
#include <cstddef>

/* The two values that fn_80039B94 passes to its material callback (placeholder name). */
struct UnkUVAnimStep_80039B94 {
    RwReal delta;
    RwReal time;
};

/* For a material with UV animations: sets their time to data->time when it is not negative,
 * advances them by data->delta and applies them when the material's MatFX effect is a UV
 * transform. Other materials are left alone. */
static RpMaterial *fn_80039C1C(RpMaterial *material, void *data) {
    const UnkUVAnimStep_80039B94 *step = static_cast<const UnkUVAnimStep_80039B94 *>(data);
    if (RpMaterialUVAnimExists(material)) {
        if (step->time >= 0.0f) {
            fn_804548EC(material, step->time);
        }
        RpMaterialUVAnimAddAnimTime(material, step->delta);
        RwInt32 effects = RpMatFXMaterialGetEffects(material);
        if (effects == rpMATFXEFFECTUVTRANSFORM || effects == rpMATFXEFFECTDUALUVTRANSFORM) {
            RpMaterialUVAnimApplyUpdate(material);
        }
    }
    return material;
}

/* Calls fn_80039C1C for each material of the atomic's geometry, if it has one. */
static RpAtomic *fn_80039BD0(RpAtomic *atomic, void *data) {
    RpGeometry *geometry = atomic->geometry;
    if (geometry != NULL) {
        RpGeometryForAllMaterials(geometry, fn_80039C1C, data);
    }
    return atomic;
}

extern "C" void fn_80039B94(RpClump *clump, float delta, float time) {
    UnkUVAnimStep_80039B94 step;
    step.delta = delta;
    step.time = time;
    if (clump != NULL) {
        RpClumpForAllAtomics(clump, fn_80039BD0, &step);
    }
}
