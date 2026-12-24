/* RenderWare frame lists in streams. */
#include "rw/rwcore.h"
#include "layout_check.h"

/* A frame's stream data (0x38 bytes) */
typedef struct _rwStreamFrame {
    /* 0x00 */ RwV3d right;
    /* 0x0C */ RwV3d up;
    /* 0x18 */ RwV3d at;
    /* 0x24 */ RwV3d pos;
    /* 0x30 */ RwInt32 parentIndex; /* -1 for a root */
    /* 0x34 */ RwUInt32 data;
} _rwStreamFrame;
CHECK_SIZEOF(_rwStreamFrame, 0x38);

/* Whether frames read are added to their parents with RwFrameAddChild, then updated from each root;
 * otherwise RwFrameAddChildNoUpdate adds them */
static RwInt32 _rwFrameListDirtyListUpdate = 1;

/* Registers a frame plugin's stream chunk callbacks */
RwInt32 RwFrameRegisterPluginStream(RwUInt32 pluginID, RwPluginDataChunkReadCallBack readCB,
                                    RwPluginDataChunkWriteCallBack writeCB,
                                    RwPluginDataChunkGetSizeCallBack getSizeCB) {
    return _rwPluginRegistryAddPluginStream(&frameTKList, pluginID, readCB, writeCB, getSizeCB);
}

/* Frees a frame list's array of frames */
rwFrameList *_rwFrameListDeinitialize(rwFrameList *frameList) {
    if (frameList->numFrames != 0) {
        RwFree(frameList->frames);
    }
    return frameList;
}

/* Reads a frame list: its structure chunk with each frame's matrix and parent, then each frame's
 * plugins' data */
rwFrameList *_rwFrameListStreamRead(RwStream *stream, rwFrameList *frameList) {
    RwInt32 numFrames;
    RwUInt32 size;
    RwUInt32 version;
    RwInt32 i;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, &size, &version)) {
        return NULL;
    }
    if (version >= rwLIBRARYBASEVERSION && version <= RW_STREAM_VERSION) {
        if (RwStreamRead(stream, &numFrames, sizeof(numFrames)) != sizeof(numFrames)) {
            return NULL;
        }
        RwMemNative32(&numFrames, sizeof(numFrames));
        frameList->numFrames = numFrames;
        frameList->frames =
            RwMalloc(numFrames * sizeof(RwFrame *), rwMEMHINTDUR_EVENT | rwID_FRAMELIST);
        if (frameList->frames == NULL) {
            RWERRORCORE((E_RW_NOMEM, numFrames * sizeof(RwFrame *)));
            return NULL;
        }

        for (i = 0; i < numFrames; i++) {
            _rwStreamFrame frameData;
            RwFrame *frame;
            RwMatrix *matrix;

            if (RwStreamRead(stream, &frameData, sizeof(frameData)) != sizeof(frameData)) {
                RwFree(frameList->frames);
                return NULL;
            }
            RwMemNative32(&frameData, sizeof(frameData));

            frame = RwFrameCreate();
            if (frame == NULL) {
                RwFree(frameList->frames);
                return NULL;
            }
            matrix = &frame->modelling;
            matrix->right = frameData.right;
            matrix->up = frameData.up;
            matrix->at = frameData.at;
            matrix->pos = frameData.pos;

            /* An orthonormal matrix keeps its orthonormal flags */
            if (0.01f >= _rwMatrixNormalError(matrix) &&
                0.01f >= _rwMatrixOrthogonalError(matrix) &&
                0.99f <= _rwMatrixDeterminant(matrix)) {
                matrix->flags &= ~rwMATRIXINTERNALIDENTITY;
            } else {
                matrix->flags &= ~(rwMATRIXINTERNALIDENTITY | rwMATRIXTYPEORTHONORMAL);
            }

            frameList->frames[i] = frame;
            if (frameData.parentIndex >= 0) {
                if (_rwFrameListDirtyListUpdate) {
                    RwFrameAddChild(frameList->frames[frameData.parentIndex], frame);
                } else {
                    RwFrameAddChildNoUpdate(frameList->frames[frameData.parentIndex], frame);
                }
            }
        }
    } else {
        RWERRORCORE((E_RW_BADVERSION));
        return NULL;
    }

    for (i = 0; i < numFrames; i++) {
        RwFrame *frame = frameList->frames[i];

        if (_rwPluginRegistryReadDataChunks(&frameTKList, stream, frame) == NULL) {
            RwFrameDestroyHierarchy(frameList->frames[0]);
            RwFree(frameList->frames);
            return NULL;
        }
        if (frame == RwFrameGetRoot(frame) && _rwFrameListDirtyListUpdate == 1) {
            RwFrameUpdateObjects(frame);
        }
    }
    return frameList;
}
