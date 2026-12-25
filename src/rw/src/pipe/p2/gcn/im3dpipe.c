/* RenderWare immediate mode 3D, GameCube: creating and destroying the platform's Im3D transform
 * and render pipelines. */
#include "rw/rwcore.h"

RwBool _rwIm3DCreatePlatformTransformPipeline(RxPipeline **globalPipe) {
    RxPipeline *pipe = RxPipelineCreate();

    if (pipe != NULL) {
        RxPipeline *lpipe;

        pipe->pluginId = rwID_COREPLUGIN;
        lpipe = RxPipelineLock(pipe);
        if (lpipe != NULL) {
            pipe = RxLockedPipeUnlock(RxLockedPipeAddFragment(
                lpipe, NULL, RxNodeDefinitionGetGameCubeImmInstance(), NULL));
            if (pipe != NULL) {
                *globalPipe = pipe;
                RwIm3DSetTransformPipeline(pipe);
                return TRUE;
            }
        }
        /* When the unlock fails, pipe is NULL here, so the new pipeline is not destroyed, as
         * in the original; when the lock fails, it is destroyed */
        _rxPipelineDestroy(pipe);
    }
    return FALSE;
}

void _rwIm3DDestroyPlatformTransformPipeline(RxPipeline **globalPipe) {
    RwIm3DSetTransformPipeline(NULL);
    if (*globalPipe != NULL) {
        _rxPipelineDestroy(*globalPipe);
        *globalPipe = NULL;
    }
}

void _rwIm3DDestroyPlatformRenderPipelines(rwIm3DRenderPipelines *globalPipes) {
    RwIm3DSetRenderPipeline(NULL, rwPRIMTYPETRILIST);
    RwIm3DSetRenderPipeline(NULL, rwPRIMTYPETRIFAN);
    RwIm3DSetRenderPipeline(NULL, rwPRIMTYPETRISTRIP);
    RwIm3DSetRenderPipeline(NULL, rwPRIMTYPELINELIST);
    RwIm3DSetRenderPipeline(NULL, rwPRIMTYPEPOLYLINE);

    /* one pipeline serves the five render primitive types */
    if (globalPipes->triList != NULL) {
        _rxPipelineDestroy(globalPipes->triList);
    }
    globalPipes->triList = NULL;
    globalPipes->triFan = NULL;
    globalPipes->triStrip = NULL;
    globalPipes->lineList = NULL;
    globalPipes->polyLine = NULL;
}

RwBool _rwIm3DCreatePlatformRenderPipelines(rwIm3DRenderPipelines *globalPipes) {
    RxPipeline *pipe = RxPipelineCreate();

    if (pipe != NULL) {
        RxPipeline *lpipe;

        pipe->pluginId = rwID_COREPLUGIN;
        lpipe = RxPipelineLock(pipe);
        if (lpipe != NULL) {
            pipe = RxLockedPipeUnlock(RxLockedPipeAddFragment(
                lpipe, NULL, RxNodeDefinitionGetGameCubeSubmitNoLight(), NULL));
            if (pipe != NULL) {
                globalPipes->triList = pipe;
                globalPipes->triFan = pipe;
                globalPipes->triStrip = pipe;
                globalPipes->lineList = pipe;
                globalPipes->polyLine = pipe;
                RwIm3DSetRenderPipeline(pipe, rwPRIMTYPETRILIST);
                RwIm3DSetRenderPipeline(pipe, rwPRIMTYPETRIFAN);
                RwIm3DSetRenderPipeline(pipe, rwPRIMTYPETRISTRIP);
                RwIm3DSetRenderPipeline(pipe, rwPRIMTYPELINELIST);
                RwIm3DSetRenderPipeline(pipe, rwPRIMTYPEPOLYLINE);
                return TRUE;
            }
        }
        /* When the unlock fails, pipe is NULL here, so the new pipeline is not destroyed, as
         * in the original; when the lock fails, it is destroyed */
        _rxPipelineDestroy(pipe);
    }
    return FALSE;
}
