/* RenderWare immediate mode 3D, GameCube: creating and destroying the platform's Im3D transform
 * and render pipelines. */
#include "rw/rwcore.h"

RwBool _rwIm3DCreatePlatformTransformPipeline(RxPipeline **transformPipeline) {
    RxPipeline *pipeline = RxPipelineCreate();

    if (pipeline != NULL) {
        RxPipeline *lockedPipeline;

        pipeline->pluginId = rwID_COREPLUGIN;
        lockedPipeline = RxPipelineLock(pipeline);
        if (lockedPipeline != NULL) {
            pipeline = RxLockedPipeUnlock(RxLockedPipeAddFragment(
                lockedPipeline, NULL, RxNodeDefinitionGetGameCubeImmInstance(), NULL));
            if (pipeline != NULL) {
                *transformPipeline = pipeline;
                RwIm3DSetTransformPipeline(pipeline);
                return TRUE;
            }
        }
        /* When the unlock fails, pipeline is NULL here, so the new pipeline is not destroyed, as
         * in the original; when the lock fails, it is destroyed */
        _rxPipelineDestroy(pipeline);
    }
    return FALSE;
}

void _rwIm3DDestroyPlatformTransformPipeline(RxPipeline **transformPipeline) {
    RwIm3DSetTransformPipeline(NULL);
    if (*transformPipeline != NULL) {
        _rxPipelineDestroy(*transformPipeline);
        *transformPipeline = NULL;
    }
}

void _rwIm3DDestroyPlatformRenderPipelines(rwIm3DRenderPipelines *renderPipelines) {
    RwIm3DSetRenderPipeline(NULL, rwPRIMTYPETRILIST);
    RwIm3DSetRenderPipeline(NULL, rwPRIMTYPETRIFAN);
    RwIm3DSetRenderPipeline(NULL, rwPRIMTYPETRISTRIP);
    RwIm3DSetRenderPipeline(NULL, rwPRIMTYPELINELIST);
    RwIm3DSetRenderPipeline(NULL, rwPRIMTYPEPOLYLINE);

    /* one pipeline serves the five render primitive types */
    if (renderPipelines->triList != NULL) {
        _rxPipelineDestroy(renderPipelines->triList);
    }
    renderPipelines->triList = NULL;
    renderPipelines->triFan = NULL;
    renderPipelines->triStrip = NULL;
    renderPipelines->lineList = NULL;
    renderPipelines->polyLine = NULL;
}

RwBool _rwIm3DCreatePlatformRenderPipelines(rwIm3DRenderPipelines *renderPipelines) {
    RxPipeline *pipeline = RxPipelineCreate();

    if (pipeline != NULL) {
        RxPipeline *lockedPipeline;

        pipeline->pluginId = rwID_COREPLUGIN;
        lockedPipeline = RxPipelineLock(pipeline);
        if (lockedPipeline != NULL) {
            pipeline = RxLockedPipeUnlock(RxLockedPipeAddFragment(
                lockedPipeline, NULL, RxNodeDefinitionGetGameCubeSubmitNoLight(), NULL));
            if (pipeline != NULL) {
                renderPipelines->triList = pipeline;
                renderPipelines->triFan = pipeline;
                renderPipelines->triStrip = pipeline;
                renderPipelines->lineList = pipeline;
                renderPipelines->polyLine = pipeline;
                RwIm3DSetRenderPipeline(pipeline, rwPRIMTYPETRILIST);
                RwIm3DSetRenderPipeline(pipeline, rwPRIMTYPETRIFAN);
                RwIm3DSetRenderPipeline(pipeline, rwPRIMTYPETRISTRIP);
                RwIm3DSetRenderPipeline(pipeline, rwPRIMTYPELINELIST);
                RwIm3DSetRenderPipeline(pipeline, rwPRIMTYPEPOLYLINE);
                return TRUE;
            }
        }
        /* When the unlock fails, pipeline is NULL here, so the new pipeline is not destroyed, as
         * in the original; when the lock fails, it is destroyed */
        _rxPipelineDestroy(pipeline);
    }
    return FALSE;
}
