/* RenderWare world sectors: the sector module, rendering a sector with the current world's sector
 * render callback, and sector plugin registration. */
#include "rw/rpworld.h"

RwPluginRegistry sectorTKList = {sizeof(RpWorldSector), sizeof(RpWorldSector), 0, 0, NULL, NULL};

static RwModuleInfo sectorModule;

/* engine plugin constructor */
void *_rpSectorOpen(void *instance, RwInt32 offset, RwInt32 size) {
    sectorModule.numInstances++;
    return instance;
}

/* engine plugin destructor */
void *_rpSectorClose(void *instance, RwInt32 offset, RwInt32 size) {
    sectorModule.numInstances--;
    return instance;
}

RpWorldSector *RpWorldSectorRender(RpWorldSector *sector) {
    return ((RpWorld *)RwEngineInstance->curWorld)->renderCallBack(sector);
}

/* plugin registration with world sectors */
RwInt32 RpWorldSectorRegisterPlugin(RwInt32 size, RwUInt32 pluginID,
                                    RwPluginObjectConstructor constructCB,
                                    RwPluginObjectDestructor destructCB,
                                    RwPluginObjectCopy copyCB) {
    RwInt32 plug =
        _rwPluginRegistryAddPlugin(&sectorTKList, size, pluginID, constructCB, destructCB, copyCB);

    return plug;
}

RwInt32 RpWorldSectorRegisterPluginStream(RwUInt32 pluginID, RwPluginDataChunkReadCallBack readCB,
                                          RwPluginDataChunkWriteCallBack writeCB,
                                          RwPluginDataChunkGetSizeCallBack getSizeCB) {
    RwInt32 plug =
        _rwPluginRegistryAddPluginStream(&sectorTKList, pluginID, readCB, writeCB, getSizeCB);

    return plug;
}
