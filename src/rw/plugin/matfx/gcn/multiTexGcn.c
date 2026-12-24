/* RenderWare material effects plugin (plugin ID 0x120): attaching the GameCube multi-texturing. */
#include "rw/rpmatfx.h"

RwBool _rpMultiTexturePlatformPluginsAttach(void) {
    if (_rpMultiTexturePluginAttach() == FALSE) {
        return FALSE;
    }
    if (_rpMaterialRegisterMultiTexturePlugin(rwID_GAMECUBE, rpID_GCNMATPLUGIN,
                                              sizeof(rpMultiTextureGameCubeExt)) == FALSE) {
        return FALSE;
    }
    if (_rpGameCubeMTDataPluginAttach() == FALSE) {
        return FALSE;
    }
    return _rpGameCubeMTPipePluginAttach();
}
