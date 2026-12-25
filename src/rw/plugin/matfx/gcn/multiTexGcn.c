/* RenderWare material effects plugin (plugin ID 0x120): attaching the GameCube multi-texturing. */
#include "rw/rpmatfx.h"

RwBool _rpMultiTexturePlatformPluginsAttach(void) {
    RwBool result;

    result = _rpMultiTexturePluginAttach();
    if (result == FALSE) {
        return FALSE;
    }
    result = _rpMaterialRegisterMultiTexturePlugin(rwID_GAMECUBE, rpID_GCNMATPLUGIN,
                                                   sizeof(rpMultiTextureGameCubeExt));
    if (result == FALSE) {
        return FALSE;
    }
    result = _rpGameCubeMTDataPluginAttach();
    if (result == FALSE) {
        return FALSE;
    }
    result = _rpGameCubeMTPipePluginAttach();
    return result;
}
