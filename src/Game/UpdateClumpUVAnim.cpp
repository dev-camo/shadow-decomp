/* Advances the UV animations of every material of a clump (USA (GUPE8P) 0x80039B94..0x80039CA0;
 * the names of the functions and of the file are inferred). Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/UpdateClumpUVAnim.h"
#include "rw/rpmatfx.h"
#include "rw/rpuvanim.h"
#include "rw/rpworld.h"
#include <cstddef>

/* The two values that UpdateClumpUVAnim passes to its material callback (name inferred). */
struct UVAnimStep {
    RwReal delta;
    RwReal time;
};

/* For a material with UV animations: sets their time to data->time when it is not negative,
 * advances them by data->delta and applies them when the material's MatFX effect is a UV
 * transform. Other materials are left alone. */
static RpMaterial *UpdateMaterialUVAnim(RpMaterial *material, void *data) {
    const UVAnimStep *step = static_cast<const UVAnimStep *>(data);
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

/* Calls UpdateMaterialUVAnim for each material of the atomic's geometry, if it has one. */
static RpAtomic *UpdateAtomicUVAnim(RpAtomic *atomic, void *data) {
    RpGeometry *geometry = atomic->geometry;
    if (geometry != NULL) {
        RpGeometryForAllMaterials(geometry, UpdateMaterialUVAnim, data);
    }
    return atomic;
}

void UpdateClumpUVAnim(RpClump *clump, float delta, float time) {
    UVAnimStep step;
    step.delta = delta;
    step.time = time;
    if (clump != NULL) {
        RpClumpForAllAtomics(clump, UpdateAtomicUVAnim, &step);
    }
}
