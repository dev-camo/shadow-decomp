/* RenderWare pipeline library: the pipeline module, which the engine opens and closes with its
 * other core modules. */
#include "rw/rwcore.h"

RwInt32 _rxPipelineGlobalsOffset;

/* Opens the pipeline module with its globals at offset in the engine instance */
void *_rwRenderPipelineOpen(void *instance, RwInt32 offset, RwInt32 size) {
    _rxPipelineGlobalsOffset = offset;
    if (_rxPipelineOpen()) {
        return instance;
    }
    return NULL;
}

/* Closes the pipeline module */
void *_rwRenderPipelineClose(void *instance, RwInt32 offset, RwInt32 size) {
    _rxPipelineClose();
    return instance;
}

RwBool _rwPipeAttach(void) {
    return TRUE;
}

void _rwPipeInitForCamera(RwCamera *camera) {}
