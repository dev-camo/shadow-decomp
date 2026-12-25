/* RenderWare skinning plugin (plugin ID 0x116), GameCube: the skin pipelines (the plain one and the
 * material effects one), and the choice of an atomic's skin pipeline. */
#include "rw/rpmatfx.h"
#include "rw/rpskin.h"

/* Opens the skin pipelines for the plugins present (flags: SKINPIPELINEOPEN*) */
RwBool _rpSkinPipelinesCreate(RwUInt32 type) {
    RxPipeline **pipelines = _rpSkinGlobals.platform.pipelines;

    if (type & SKINPIPELINEOPENGENERIC) {
        pipelines[rpSKINTYPEGENERIC] =
            _rpDlAtomicPipelineCreate(rpID_SKINPLUGIN, rpSKINTYPEGENERIC, _rpSkinInstanceCallback,
                                      _rpSkinAtomicReinstanceCallBack,
                                      _rxGCAtomicDefaultLightingCallback, _rpSkinRenderCallback);
    }
    if (type & SKINPIPELINEOPENMATFX) {
        pipelines[rpSKINTYPEMATFX] = _rpDlAtomicPipelineCreate(
            rpID_SKINPLUGIN, rpSKINTYPEMATFX, _rpSkinMatFXAtomicInstanceCallBack,
            _rpSkinMatFXAtomicReinstanceCallBack, _rxGCAtomicDefaultLightingCallback,
            _rpSkinMatFXRenderCallback);
    }
    return TRUE;
}

/* Closes the skin pipelines */
RwBool _rpSkinPipelinesDestroy(void) {
    RxPipeline **pipelines = _rpSkinGlobals.platform.pipelines;

    if (pipelines[rpSKINTYPEGENERIC] != NULL) {
        _rxPipelineDestroy(pipelines[rpSKINTYPEGENERIC]);
        pipelines[rpSKINTYPEGENERIC] = NULL;
    }
    if (pipelines[rpSKINTYPEMATFX] != NULL) {
        _rxPipelineDestroy(pipelines[rpSKINTYPEMATFX]);
        pipelines[rpSKINTYPEMATFX] = NULL;
    }
    return TRUE;
}

/* Puts a skinned atomic in a skin pipeline: the given type, or by whether it has material
 * effects */
RpAtomic *_rpSkinPipelinesAttach(RpAtomic *atomic, RpSkinType type) {
    RwUInt32 index;
    RxPipeline *pipeline;
    RpSkin *skin = RpSkinGeometryGetSkin(atomic->geometry);

    switch (type) {
    case rpSKINTYPEGENERIC:
        skin->platformData.skinType = rpSKINTYPEGENERIC;
        index = rpSKINTYPEGENERIC;
        break;
    case rpSKINTYPEMATFX:
        skin->platformData.skinType = rpSKINTYPEMATFX;
        index = rpSKINTYPEMATFX;
        break;
    case rpNASKINTYPE:
    default:
        if (RpAtomicGetPluginOffset(rpID_MATFXPLUGIN) > 0 && RpMatFXAtomicQueryEffects(atomic)) {
            skin->platformData.skinType = rpSKINTYPEMATFX;
            index = rpSKINTYPEMATFX;
        } else {
            skin->platformData.skinType = rpSKINTYPEGENERIC;
            index = rpSKINTYPEGENERIC;
        }
        break;
    }
    pipeline = _rpSkinGlobals.platform.pipelines[index];
    atomic->pipeline = pipeline;
    return atomic;
}
