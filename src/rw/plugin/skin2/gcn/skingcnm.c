/* RenderWare skinning plugin (plugin ID 0x116), GameCube: the skin pipelines (the plain one and the
 * material effects one), and the choice of an atomic's skin pipeline. */
#include "rw/rpmatfx.h"
#include "rw/rpskin.h"

/* Opens the skin pipelines for the plugins present (flags: SKINPIPELINEOPEN*) */
RwBool fn_80451D60(RwUInt32 flags) {
    SkinGlobals *globals = &lbl_8056D708;

    if (flags & SKINPIPELINEOPENGENERIC) {
        globals->pipelines[SKINPIPELINEGENERIC] = _rpDlAtomicPipelineCreate(
            rpID_SKINPLUGIN, SKINPIPELINEGENERIC, (RpGameCubeInstanceCallBack)fn_8044D924,
            (RpGameCubeInstanceCallBack)fn_8044DA3C, _rxGCAtomicDefaultLightingCallback,
            (RpGameCubeRenderCallBack)fn_8044DE74);
    }
    if (flags & SKINPIPELINEOPENMATFX) {
        globals->pipelines[SKINPIPELINEMATFX] =
            _rpDlAtomicPipelineCreate(rpID_SKINPLUGIN, SKINPIPELINEMATFX, fn_80451A6C, fn_80451B20,
                                      _rxGCAtomicDefaultLightingCallback, fn_80451BCC);
    }
    return TRUE;
}

/* Closes the skin pipelines */
RwBool fn_80451E0C(void) {
    SkinGlobals *globals = &lbl_8056D708;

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
RpAtomic *fn_80451E6C(RpAtomic *atomic, RwInt32 type) {
    RpSkin *skin = fn_8044CCAC(atomic->geometry);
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
        if (RpAtomicGetPluginOffset(rpID_MATFXPLUGIN) > 0 && fn_804A2064(atomic)) {
            skin->pipelineType = SKINPIPELINEMATFX;
            pipeline = SKINPIPELINEMATFX;
        } else {
            skin->pipelineType = SKINPIPELINEGENERIC;
            pipeline = SKINPIPELINEGENERIC;
        }
        break;
    }
    atomic->pipeline = lbl_8056D708.pipelines[pipeline];
    return atomic;
}
