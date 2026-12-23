/* RenderWare world sectors: the sector module, rendering a sector with the current world's sector
 * render callback, and sector plugin registration. */
#include "rw/rpworld.h"

RwPluginRegistry lbl_8056D880 = {sizeof(RpWorldSector), sizeof(RpWorldSector), 0, 0, NULL, NULL};

static RwModuleInfo lbl_805F14F8;

/* engine plugin constructor */
void *fn_8045F2A0(void *instance, RwInt32 offset, RwInt32 size) {
    lbl_805F14F8.numInstances++;
    return instance;
}

/* engine plugin destructor */
void *fn_8045F2B4(void *instance, RwInt32 offset, RwInt32 size) {
    lbl_805F14F8.numInstances--;
    return instance;
}

RpWorldSector *fn_8045F2C8(RpWorldSector *sector) {
    return ((RpWorld *)RwEngineInstance->curWorld)->renderCallBack(sector);
}

/* plugin registration with world sectors */
RwInt32 fn_8045F2F8(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB,
                    RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB) {
    RwInt32 plug =
        _rwPluginRegistryAddPlugin(&lbl_8056D880, size, pluginID, constructCB, destructCB, copyCB);

    return plug;
}

RwInt32 fn_8045F338(RwUInt32 pluginID, RwPluginDataChunkReadCallBack readCB,
                    RwPluginDataChunkWriteCallBack writeCB,
                    RwPluginDataChunkGetSizeCallBack getSizeCB) {
    RwInt32 plug =
        _rwPluginRegistryAddPluginStream(&lbl_8056D880, pluginID, readCB, writeCB, getSizeCB);

    return plug;
}
