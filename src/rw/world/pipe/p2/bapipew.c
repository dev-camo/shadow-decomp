/* RenderWare world pipelines: the default sector and atomic pipelines, and opening and closing the
 * pipeline globals. */
#include "rw/rpworld.h"

/* Sets the default world sector pipeline, or the platform's for NULL */
RxPipeline *RpWorldSetDefaultSectorPipeline(RxPipeline *pipeline) {
    if (pipeline == NULL) {
        /* the platform's pipeline, else none (the original tests it with no other fallback) */
        RxPipeline *platform = RXPIPELINEGLOBAL(platformWorldSectorPipeline);

        if (platform != NULL) {
            pipeline = platform;
        } else {
            pipeline = NULL;
        }
    }
    RXPIPELINEGLOBAL(currentWorldSectorPipeline) = pipeline;
    return pipeline;
}

/* Sets the default atomic pipeline, or the platform's for NULL */
RxPipeline *RpAtomicSetDefaultPipeline(RxPipeline *pipeline) {
    if (pipeline == NULL) {
        /* the platform's pipeline, else none (the original tests it with no other fallback) */
        RxPipeline *platform = RXPIPELINEGLOBAL(platformAtomicPipeline);

        if (platform != NULL) {
            pipeline = platform;
        } else {
            pipeline = NULL;
        }
    }
    RXPIPELINEGLOBAL(currentAtomicPipeline) = pipeline;
    return pipeline;
}

/* Closes the pipelines */
void _rpWorldPipelineClose(void) {
    _rpDestroyPlatformWorldSectorPipelines();
    _rpDestroyPlatformAtomicPipelines();
    _rpDestroyPlatformMaterialPipelines();
}

/* Opens the pipelines: TRUE on success */
RwBool _rpWorldPipelineOpen(void) {
    RwBool success;

    RXPIPELINEGLOBAL(currentAtomicPipeline) = NULL;
    RXPIPELINEGLOBAL(currentWorldSectorPipeline) = NULL;
    RXPIPELINEGLOBAL(currentMaterialPipeline) = NULL;
    RXPIPELINEGLOBAL(genericAtomicPipeline) = NULL;
    RXPIPELINEGLOBAL(genericWorldSectorPipeline) = NULL;
    RXPIPELINEGLOBAL(genericMaterialPipeline) = NULL;
    RXPIPELINEGLOBAL(platformAtomicPipeline) = NULL;
    RXPIPELINEGLOBAL(platformWorldSectorPipeline) = NULL;
    RXPIPELINEGLOBAL(platformMaterialPipeline) = NULL;

    success = _rpCreatePlatformMaterialPipelines();
    if (success) {
        success = _rpCreatePlatformAtomicPipelines();
    }
    if (success) {
        success = _rpCreatePlatformWorldSectorPipelines();
    }
    if (success) {
        return TRUE;
    }
    _rpWorldPipelineClose();
    return FALSE;
}

/* The pipeline plugin attachment: nothing to attach */
RwBool _rpWorldPipeAttach(void) {
    return TRUE;
}
