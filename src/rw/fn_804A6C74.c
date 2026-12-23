/* RenderWare material effects plugin (plugin ID 0x120): attaching the GameCube multi-texturing. */
#include "rw/rpmatfx.h"

RwBool fn_804A6C74(void) {
    if (fn_804A8E90() == FALSE) {
        return FALSE;
    }
    if (fn_804A8EFC(rwID_GAMECUBE, rpID_GCNMATPLUGIN, sizeof(MTGameCubeMaterialData)) == FALSE) {
        return FALSE;
    }
    if (fn_804A5F08() == FALSE) {
        return FALSE;
    }
    return fn_804A6C30();
}
