/* RenderWare frame lists in streams. */
#include "rw/rwcore.h"
#include "layout_check.h"

/* The stream header of a frame list */
typedef struct _rwStreamFrameList {
    /* 0x0 */ RwInt32 numFrames;
} _rwStreamFrameList;
CHECK_SIZEOF(_rwStreamFrameList, 0x4);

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
    RwInt32 plug =
        _rwPluginRegistryAddPluginStream(&frameTKList, pluginID, readCB, writeCB, getSizeCB);

    return plug;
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
    _rwStreamFrameList fl;
    RwInt32 i;
    RwUInt32 size;
    RwUInt32 version;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, &size, &version)) {
        return NULL;
    }
    if (version >= rwLIBRARYBASEVERSION && version <= RW_STREAM_VERSION) {
        if (RwStreamRead(stream, &fl, sizeof(fl)) != sizeof(fl)) {
            return NULL;
        }
        RwMemNative32(&fl, sizeof(fl));
        frameList->numFrames = fl.numFrames;
        frameList->frames =
            RwMalloc(fl.numFrames * sizeof(RwFrame *), rwMEMHINTDUR_EVENT | rwID_FRAMELIST);
        if (frameList->frames == NULL) {
            RWERRORCORE((E_RW_NOMEM, fl.numFrames * sizeof(RwFrame *)));
            return NULL;
        }

        for (i = 0; i < fl.numFrames; i++) {
            _rwStreamFrame f;
            RwFrame *frame;
            RwMatrix *mat;

            if (RwStreamRead(stream, &f, sizeof(f)) != sizeof(f)) {
                RwFree(frameList->frames);
                return NULL;
            }
            RwMemNative32(&f, sizeof(f));

            frame = RwFrameCreate();
            if (frame == NULL) {
                RwFree(frameList->frames);
                return NULL;
            }
            mat = &frame->modelling;
            mat->right = f.right;
            mat->up = f.up;
            mat->at = f.at;
            mat->pos = f.pos;

            /* An orthonormal matrix keeps its orthonormal flags */
            if (0.01f >= _rwMatrixNormalError(mat) && 0.01f >= _rwMatrixOrthogonalError(mat) &&
                0.99f <= _rwMatrixDeterminant(mat)) {
                mat->flags &= ~rwMATRIXINTERNALIDENTITY;
            } else {
                mat->flags &= ~(rwMATRIXINTERNALIDENTITY | rwMATRIXTYPEORTHONORMAL);
            }

            frameList->frames[i] = frame;
            if (f.parentIndex >= 0) {
                if (_rwFrameListDirtyListUpdate) {
                    RwFrameAddChild(frameList->frames[f.parentIndex], frame);
                } else {
                    RwFrameAddChildNoUpdate(frameList->frames[f.parentIndex], frame);
                }
            }
        }
    } else {
        RWERRORCORE((E_RW_BADVERSION));
        return NULL;
    }

    for (i = 0; i < fl.numFrames; i++) {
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
