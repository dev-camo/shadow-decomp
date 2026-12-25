/* RenderWare cameras in streams. */
#include "rw/rwcore.h"
#include <string.h>
#include "layout_check.h"

/* A camera's stream data (0x20 bytes) */
typedef struct rwStreamCamera {
    /* 0x00 */ RwV2d viewWindow;
    /* 0x08 */ RwV2d viewOffset;
    /* 0x10 */ RwReal nearPlane;
    /* 0x14 */ RwReal farPlane;
    /* 0x18 */ RwReal fogPlane;
    /* 0x1C */ RwUInt32 projection;
} rwStreamCamera;
CHECK_SIZEOF(rwStreamCamera, 0x20);

/* Registers a camera plugin's stream chunk callbacks */
RwInt32 RwCameraRegisterPluginStream(RwUInt32 pluginID, RwPluginDataChunkReadCallBack readCB,
                                     RwPluginDataChunkWriteCallBack writeCB,
                                     RwPluginDataChunkGetSizeCallBack getSizeCB) {
    RwInt32 plug =
        _rwPluginRegistryAddPluginStream(&cameraTKList, pluginID, readCB, writeCB, getSizeCB);

    return plug;
}

/* Reads a camera: its structure chunk, then its plugins' data */
RwCamera *RwCameraStreamRead(RwStream *stream) {
    RwCamera *camera;
    rwStreamCamera cam;
    RwUInt32 size;
    RwUInt32 version;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, &size, &version)) {
        return NULL;
    }
    if (version >= rwLIBRARYBASEVERSION && version <= RW_STREAM_VERSION) {
        memset(&cam, 0, sizeof(cam));
        if (RwStreamRead(stream, &cam, size) != size) {
            return NULL;
        }
        RwMemNative32(&cam, sizeof(cam));

        camera = RwCameraCreate();
        if (camera == NULL) {
            return NULL;
        }
        if (_rwPluginRegistryReadDataChunks(&cameraTKList, stream, camera) == NULL) {
            return NULL;
        }
        RwCameraSetViewWindow(camera, &cam.viewWindow);
        RwCameraSetViewOffset(camera, &cam.viewOffset);
        RwCameraSetNearClipPlane(camera, cam.nearPlane);
        RwCameraSetFarClipPlane(camera, cam.farPlane);
        camera->fogPlane = cam.fogPlane;
        RwCameraSetProjection(camera, cam.projection);
        return camera;
    }
    RWERRORCORE((E_RW_BADVERSION));
    return NULL;
}
