/* RenderWare GameCube world pipelines: attaching the world device's plugins, and opening and
 * closing the platform pipelines. */
#include "rw/rpworld.h"

/* Attaches the world device plugins: TRUE on success */
RwBool _rxWorldDevicePluginAttach(void) {
    if (!_rpDlVtxFmtPluginAttach()) {
        return FALSE;
    }
    if (!_rpDlLightPluginAttach()) {
        return FALSE;
    }
    return TRUE;
}

/* the platform pipeline open and close steps */
RwBool _rpCreatePlatformMaterialPipelines(void) {
    return TRUE;
}

void _rpDestroyPlatformMaterialPipelines(void) {}

RwBool _rpCreatePlatformWorldSectorPipelines(void) {
    RxPipeline *pipe = _rpDlSectorPipelineCreate(
        rwID_WORLDPLUGIN, 0, _rxGCSectorDefaultInstanceCallback, NULL,
        _rxGCSectorDefaultLightingCallback, (RpGameCubeSectorCallBack)_rxGCDefaultRenderCallback);

    if (pipe != NULL) {
        RXPIPELINEGLOBAL(platformWorldSectorPipeline) = pipe;
        RpWorldSetDefaultSectorPipeline(pipe);
        return TRUE;
    }
    return FALSE;
}

void _rpDestroyPlatformWorldSectorPipelines(void) {
    RpWorldSetDefaultSectorPipeline(NULL);
    if (RXPIPELINEGLOBAL(platformWorldSectorPipeline) != NULL) {
        _rxPipelineDestroy(RXPIPELINEGLOBAL(platformWorldSectorPipeline));
        RXPIPELINEGLOBAL(platformWorldSectorPipeline) = NULL;
    }
}

RwBool _rpCreatePlatformAtomicPipelines(void) {
    RxPipeline *pipe = _rpDlAtomicPipelineCreate(
        rwID_WORLDPLUGIN, 0, (RpGameCubeInstanceCallBack)_rxGCAtomicDefaultInstanceCallback,
        _rxGCAtomicDefaultReinstanceCallback, _rxGCAtomicDefaultLightingCallback,
        (RpGameCubeRenderCallBack)_rxGCDefaultRenderCallback);

    if (pipe != NULL) {
        RXPIPELINEGLOBAL(platformAtomicPipeline) = pipe;
        RpAtomicSetDefaultPipeline(pipe);
        return TRUE;
    }
    return FALSE;
}

void _rpDestroyPlatformAtomicPipelines(void) {
    RpAtomicSetDefaultPipeline(NULL);
    if (RXPIPELINEGLOBAL(platformAtomicPipeline) != NULL) {
        _rxPipelineDestroy(RXPIPELINEGLOBAL(platformAtomicPipeline));
        RXPIPELINEGLOBAL(platformAtomicPipeline) = NULL;
    }
}
