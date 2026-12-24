/* RenderWare skinning plugin (plugin ID 0x116), GameCube: the skin pipelines (the plain one and the
 * material effects one), and the choice of an atomic's skin pipeline. */
#include "rw/rpmatfx.h"
#include "rw/rpskin.h"

/* Opens the skin pipelines for the plugins present (flags: SKINPIPELINEOPEN*) */
RwBool _rpSkinPipelinesCreate(RwUInt32 flags) {
    SkinGlobals *globals = &_rpSkinGlobals;

    if (flags & SKINPIPELINEOPENGENERIC) {
        globals->pipelines[rpSKINTYPEGENERIC] = _rpDlAtomicPipelineCreate(
            rpID_SKINPLUGIN, rpSKINTYPEGENERIC, (RpGameCubeInstanceCallBack)_rpSkinInstanceCallback,
            (RpGameCubeInstanceCallBack)_rpSkinAtomicReinstanceCallBack,
            _rxGCAtomicDefaultLightingCallback, (RpGameCubeRenderCallBack)_rpSkinRenderCallback);
    }
    if (flags & SKINPIPELINEOPENMATFX) {
        globals->pipelines[rpSKINTYPEMATFX] = _rpDlAtomicPipelineCreate(
            rpID_SKINPLUGIN, rpSKINTYPEMATFX, _rpSkinMatFXAtomicInstanceCallBack,
            _rpSkinMatFXAtomicReinstanceCallBack, _rxGCAtomicDefaultLightingCallback,
            _rpSkinMatFXRenderCallback);
    }
    return TRUE;
}

/* Closes the skin pipelines */
RwBool _rpSkinPipelinesDestroy(void) {
    SkinGlobals *globals = &_rpSkinGlobals;

    if (globals->pipelines[rpSKINTYPEGENERIC] != NULL) {
        _rxPipelineDestroy(globals->pipelines[rpSKINTYPEGENERIC]);
        globals->pipelines[rpSKINTYPEGENERIC] = NULL;
    }
    if (globals->pipelines[rpSKINTYPEMATFX] != NULL) {
        _rxPipelineDestroy(globals->pipelines[rpSKINTYPEMATFX]);
        globals->pipelines[rpSKINTYPEMATFX] = NULL;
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
        skin->pipelineType = rpSKINTYPEGENERIC;
        pipeline = rpSKINTYPEGENERIC;
        break;
    case rpSKINTYPEMATFX:
        skin->pipelineType = rpSKINTYPEMATFX;
        pipeline = rpSKINTYPEMATFX;
        break;
    case rpNASKINTYPE:
    default:
        if (RpAtomicGetPluginOffset(rpID_MATFXPLUGIN) > 0 && RpMatFXAtomicQueryEffects(atomic)) {
            skin->pipelineType = rpSKINTYPEMATFX;
            pipeline = rpSKINTYPEMATFX;
        } else {
            skin->pipelineType = rpSKINTYPEGENERIC;
            pipeline = rpSKINTYPEGENERIC;
        }
        break;
    }
    atomic->pipeline = _rpSkinGlobals.pipelines[pipeline];
    return atomic;
}
