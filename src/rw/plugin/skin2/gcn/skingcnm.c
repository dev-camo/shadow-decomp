/* RenderWare skinning plugin (plugin ID 0x116), GameCube: the skin pipelines (the plain one and the
 * material effects one), and the choice of an atomic's skin pipeline. */
#include "rw/rpmatfx.h"
#include "rw/rpskin.h"

/* Opens the skin pipelines for the plugins present (flags: SKINPIPELINEOPEN*) */
RwBool _rpSkinPipelinesCreate(RwUInt32 flags) {
    SkinGlobals *globals = &_rpSkinGlobals;

    if (flags & SKINPIPELINEOPENGENERIC) {
        globals->pipelines[SKINPIPELINEGENERIC] = _rpDlAtomicPipelineCreate(
            rpID_SKINPLUGIN, SKINPIPELINEGENERIC,
            (RpGameCubeInstanceCallBack)_rpSkinInstanceCallback,
            (RpGameCubeInstanceCallBack)_rpSkinAtomicReinstanceCallBack,
            _rxGCAtomicDefaultLightingCallback, (RpGameCubeRenderCallBack)_rpSkinRenderCallback);
    }
    if (flags & SKINPIPELINEOPENMATFX) {
        globals->pipelines[SKINPIPELINEMATFX] = _rpDlAtomicPipelineCreate(
            rpID_SKINPLUGIN, SKINPIPELINEMATFX, _rpSkinMatFXAtomicInstanceCallBack,
            _rpSkinMatFXAtomicReinstanceCallBack, _rxGCAtomicDefaultLightingCallback,
            _rpSkinMatFXRenderCallback);
    }
    return TRUE;
}

/* Closes the skin pipelines */
RwBool _rpSkinPipelinesDestroy(void) {
    SkinGlobals *globals = &_rpSkinGlobals;

    if (globals->pipelines[SKINPIPELINEGENERIC] != NULL) {
        _rxPipelineDestroy(globals->pipelines[SKINPIPELINEGENERIC]);
        globals->pipelines[SKINPIPELINEGENERIC] = NULL;
    }
    if (globals->pipelines[SKINPIPELINEMATFX] != NULL) {
        _rxPipelineDestroy(globals->pipelines[SKINPIPELINEMATFX]);
        globals->pipelines[SKINPIPELINEMATFX] = NULL;
    }
    return TRUE;
}

/* Puts a skinned atomic in a skin pipeline: the given type, or by whether it has material
 * effects */
RpAtomic *_rpSkinPipelinesAttach(RpAtomic *atomic, RwInt32 type) {
    RpSkin *skin = RpSkinGeometryGetSkin(atomic->geometry);
    RwInt32 pipeline;

    switch (type) {
    case SKINPIPELINEGENERIC:
        skin->pipelineType = SKINPIPELINEGENERIC;
        pipeline = SKINPIPELINEGENERIC;
        break;
    case SKINPIPELINEMATFX:
        skin->pipelineType = SKINPIPELINEMATFX;
        pipeline = SKINPIPELINEMATFX;
        break;
    case SKINPIPELINEAUTO:
    default:
        if (RpAtomicGetPluginOffset(rpID_MATFXPLUGIN) > 0 && RpMatFXAtomicQueryEffects(atomic)) {
            skin->pipelineType = SKINPIPELINEMATFX;
            pipeline = SKINPIPELINEMATFX;
        } else {
            skin->pipelineType = SKINPIPELINEGENERIC;
            pipeline = SKINPIPELINEGENERIC;
        }
        break;
    }
    atomic->pipeline = _rpSkinGlobals.pipelines[pipeline];
    return atomic;
}
