/* RenderWare particle tank plugin (plugin ID 0x12F), GameCube: the engine plugin data that holds
 * the tank pipeline. */
#include "rw/rpptank.h"

RxPipeline *lbl_805F1450; /* the tank pipeline */

/* Engine plugin constructor: creates the tank pipeline */
void *fn_804485BC(void *object, RwInt32 offset, RwInt32 size) {
    lbl_805F1450 =
        _rpDlAtomicPipelineCreate(rpID_PTANKPLUGIN, 0, NULL, NULL, fn_80448CB0, fn_80448D04);
    return object;
}

/* Engine plugin destructor: destroys the tank pipeline */
void *fn_80448610(void *object, RwInt32 offset, RwInt32 size) {
    if (lbl_805F1450 != NULL) {
        _rxPipelineDestroy(lbl_805F1450);
        lbl_805F1450 = NULL;
    }
    return object;
}
