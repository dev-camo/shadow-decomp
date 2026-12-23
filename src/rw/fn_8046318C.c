/* RenderWare GameCube world pipelines: attaching the world device's plugins, and opening and
 * closing the platform pipelines. A debug build of another GameCube game with this version of the
 * library has these functions in wrldpipe.c. */
#include "rw/rpworld.h"

/* Attaches the world device plugins: TRUE on success */
RwBool fn_8046318C(void) {
    if (!fn_80462ED4()) {
        return FALSE;
    }
    if (!fn_804647C8()) {
        return FALSE;
    }
    return TRUE;
}

/* the platform pipeline open and close steps */
RwBool fn_804631CC(void) {
    return TRUE;
}

void fn_804631D4(void) {}

RwBool fn_804631D8(void) {
    RxPipeline *pipe = fn_80463D28(rwID_WORLDPLUGIN, 0, fn_80463F10, NULL, fn_80463DF4,
                                   (RpGameCubeSectorCallBack)fn_80462914);

    if (pipe != NULL) {
        RXPIPELINEGLOBAL(platformWorldSectorPipeline) = pipe;
        fn_804626F8(pipe);
        return TRUE;
    }
    return FALSE;
}

void fn_80463244(void) {
    fn_804626F8(NULL);
    if (RXPIPELINEGLOBAL(platformWorldSectorPipeline) != NULL) {
        fn_8049B800(RXPIPELINEGLOBAL(platformWorldSectorPipeline));
        RXPIPELINEGLOBAL(platformWorldSectorPipeline) = NULL;
    }
}

RwBool fn_80463298(void) {
    RxPipeline *pipe = fn_8046335C(rwID_WORLDPLUGIN, 0, (RpGameCubeInstanceCallBack)fn_804639AC,
                                   fn_80463840, fn_80463428, (RpGameCubeRenderCallBack)fn_80462914);

    if (pipe != NULL) {
        RXPIPELINEGLOBAL(platformAtomicPipeline) = pipe;
        fn_80462734(pipe);
        return TRUE;
    }
    return FALSE;
}

void fn_80463308(void) {
    fn_80462734(NULL);
    if (RXPIPELINEGLOBAL(platformAtomicPipeline) != NULL) {
        fn_8049B800(RXPIPELINEGLOBAL(platformAtomicPipeline));
        RXPIPELINEGLOBAL(platformAtomicPipeline) = NULL;
    }
}
