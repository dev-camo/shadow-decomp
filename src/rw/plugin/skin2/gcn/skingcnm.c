/* RenderWare skinning plugin (plugin ID 0x116), GameCube: the skin pipelines (the plain one and the
 * material effects one), and the choice of an atomic's skin pipeline. */
#include "rw/rpmatfx.h"
#include "rw/rpskin.h"

/* Opens the skin pipelines for the plugins present (flags: SKINPIPELINEOPEN*) */
RwBool _rpSkinPipelinesCreate(RwUInt32 flags) {
    SkinGlobals *globals = &_rpSkinGlobals;

    if (flags & SKINPIPELINEOPENGENERIC) {
        globals->platform.pipelines[rpSKINTYPEGENERIC] = _rpDlAtomicPipelineCreate(
            rpID_SKINPLUGIN, rpSKINTYPEGENERIC, (RpGameCubeInstanceCallBack)_rpSkinInstanceCallback,
            (RpGameCubeInstanceCallBack)_rpSkinAtomicReinstanceCallBack,
            _rxGCAtomicDefaultLightingCallback, (RpGameCubeRenderCallBack)_rpSkinRenderCallback);
    }
    if (flags & SKINPIPELINEOPENMATFX) {
        globals->platform.pipelines[rpSKINTYPEMATFX] = _rpDlAtomicPipelineCreate(
            rpID_SKINPLUGIN, rpSKINTYPEMATFX, _rpSkinMatFXAtomicInstanceCallBack,
            _rpSkinMatFXAtomicReinstanceCallBack, _rxGCAtomicDefaultLightingCallback,
            _rpSkinMatFXRenderCallback);
    }
    return TRUE;
}

/* Closes the skin pipelines */
RwBool _rpSkinPipelinesDestroy(void) {
    SkinGlobals *globals = &_rpSkinGlobals;

    if (globals->platform.pipelines[rpSKINTYPEGENERIC] != NULL) {
        _rxPipelineDestroy(globals->platform.pipelines[rpSKINTYPEGENERIC]);
        globals->platform.pipelines[rpSKINTYPEGENERIC] = NULL;
    }
    if (globals->platform.pipelines[rpSKINTYPEMATFX] != NULL) {
        _rxPipelineDestroy(globals->platform.pipelines[rpSKINTYPEMATFX]);
        globals->platform.pipelines[rpSKINTYPEMATFX] = NULL;
    }
    return TRUE;
}

/* Puts a skinned atomic in a skin pipeline: the given type, or by whether it has material
 * effects */
RpAtomic *_rpSkinPipelinesAttach(RpAtomic *atomic, RpSkinType type) {
    RpSkin *skin = RpSkinGeometryGetSkin(atomic->geometry);
    RwInt32 pipeline;

    switch (type) {
    case rpSKINTYPEGENERIC:
        skin->platformData.skinType = rpSKINTYPEGENERIC;
        pipeline = rpSKINTYPEGENERIC;
        break;
    case rpSKINTYPEMATFX:
        skin->platformData.skinType = rpSKINTYPEMATFX;
        pipeline = rpSKINTYPEMATFX;
        break;
    case rpNASKINTYPE:
    default:
        if (RpAtomicGetPluginOffset(rpID_MATFXPLUGIN) > 0 && RpMatFXAtomicQueryEffects(atomic)) {
            skin->platformData.skinType = rpSKINTYPEMATFX;
            pipeline = rpSKINTYPEMATFX;
        } else {
            skin->platformData.skinType = rpSKINTYPEGENERIC;
            pipeline = rpSKINTYPEGENERIC;
        }
        break;
    }
    atomic->pipeline = _rpSkinGlobals.platform.pipelines[pipeline];
    return atomic;
}
