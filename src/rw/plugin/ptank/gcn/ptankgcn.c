/* RenderWare particle tank plugin (plugin ID 0x12F), GameCube: the engine plugin data that holds
 * the tank pipeline. */
#include "rw/rpptank.h"

RxPipeline *_rxPTankGameCubeRenderPipeline;

/* Engine plugin constructor: creates the tank pipeline */
void *PTankOpen(void *object, RwInt32 offset, RwInt32 size) {
    _rxPTankGameCubeRenderPipeline =
        _rpDlAtomicPipelineCreate(rpID_PTANKPLUGIN, 0, NULL, NULL, _rxPTankGameCubeLightingCallback,
                                  _rxPTankGameCubeRenderCallBack);
    return object;
}

/* Engine plugin destructor: destroys the tank pipeline */
void *PTankClose(void *object, RwInt32 offset, RwInt32 size) {
    if (_rxPTankGameCubeRenderPipeline != NULL) {
        _rxPipelineDestroy(_rxPTankGameCubeRenderPipeline);
        _rxPTankGameCubeRenderPipeline = NULL;
    }
    return object;
}
