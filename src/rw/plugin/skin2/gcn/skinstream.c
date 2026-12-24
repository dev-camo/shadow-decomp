/* RenderWare skinning plugin (plugin ID 0x116), GameCube: the stream format of a skin's native data
 * (the byte weights and indices the kernels read). */
#include "rw/rpskin.h"
#include <string.h>

/* The size of a native skin in the stream. The bind-pose buffers go back to the geometry's
 * instanced data first, which the generic instancing then owns. */
RwInt32 _rpSkinGeometryNativeSize(const RpGeometry *geometry) {
    RwInt32 size;
    RpSkin *skin = RPSKINGEOMETRYGETDATA(geometry);

    /* the struct chunk header, the platform and the counts, then the used bones */
    size = skin->numBoneIds + 20;
    if (skin->maxNumWeightsForVertex > 1) {
        size += geometry->numVertices * (skin->maxNumWeightsForVertex * 2);
    }
    size += skin->numBones * sizeof(RwMatrix);
    if (skin->positions != NULL) {
        RpGameCubeInstanceData *vbHeader = (RpGameCubeInstanceData *)(geometry->repEntry + 1);

        SKINVERTEXBUFFERENTRY(vbHeader->vertexDescriptors[0].data)->ownerRef = NULL;
        vbHeader->vertexDescriptors[0].data = skin->positions;
        if (geometry->flags & rpGEOMETRYNORMALS) {
            vbHeader->vertexDescriptors[1].data = skin->normals;
        }
        geometry->repEntry->destroyNotify = _rxGCResEntryWaitDone;
        skin->positions = NULL;
        skin->normals = NULL;
    }
    size += _rpSkinSplitDataStreamGetSize(skin);
    return size;
}

/* Writes a native skin: a struct chunk with the platform, the counts, the used bones, the byte
 * indices and weights, the matrices and the split data */
RwStream *_rpSkinGeometryNativeWrite(RwStream *stream, const RpGeometry *geometry) {
    RwPlatformID id = rwID_GAMECUBE;
    RwUInt32 skinInfo;
    RwInt32 numVertices;
    RwInt32 size;
    RwInt32 maxWeights;
    const RpSkin *skin;

    if (_rwStreamWriteVersionedChunkHeader(stream, rwID_STRUCT,
                                           _rpSkinGeometryNativeSize(geometry) - 12,
                                           RW_STREAM_VERSION, RW_STREAM_BUILD) == NULL) {
        return NULL;
    }
    if (RwStreamWriteInt32(stream, (RwInt32 *)&id, sizeof(RwInt32)) == NULL) {
        return NULL;
    }

    numVertices = geometry->numVertices;
    skin = RPSKINGEOMETRYGETDATA(geometry);
    /* the byte lengths below use this count, read with the packed counts */
    maxWeights = skin->maxNumWeightsForVertex;
    skinInfo =
        ((maxWeights & 0xFF) << 16) | ((skin->numBoneIds & 0xFF) << 8) | (skin->numBones & 0xFF);
    if (RwStreamWriteInt32(stream, (RwInt32 *)&skinInfo, sizeof(RwUInt32)) == NULL) {
        return NULL;
    }
    if (RwStreamWrite(stream, skin->boneIds, skin->numBoneIds) == NULL) {
        return NULL;
    }
    if (skin->maxNumWeightsForVertex > 1) {
        size = maxWeights * numVertices;
        if (RwStreamWrite(stream, skin->indices, size) == NULL) {
            return NULL;
        }
        if (RwStreamWrite(stream, skin->weights, size) == NULL) {
            return NULL;
        }
    }
    if (RwStreamWrite(stream, skin->skinToBoneMatrices, skin->numBones * sizeof(RwMatrix)) ==
        NULL) {
        return NULL;
    }
    if (_rpSkinSplitDataStreamWrite(stream, skin) != NULL) {
        return stream;
    }
    return NULL;
}

/* Reads a native skin; its byte weights and indices, matrices and used bones share one block */
RwStream *_rpSkinGeometryNativeRead(RwStream *stream, RpGeometry *geometry) {
    RwUInt32 version;
    RwUInt32 size;
    RwUInt32 skinInfo;
    RwInt32 numVertices;
    RwPlatformID id;
    RpSkin *skin;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, &size, &version)) {
        return NULL;
    }
    if (version < rwLIBRARYBASEVERSION || version > RW_STREAM_VERSION) {
        RWERRORPLUGIN(rpID_SKINPLUGIN, (E_RW_BADVERSION));
        return NULL;
    }
    if (RwStreamReadInt32(stream, (RwInt32 *)&id, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
    if (id != rwID_GAMECUBE) {
        return NULL;
    }

    skin = RwFreeListAlloc(_rpSkinGlobals.freeList, rwMEMHINT_SKIN);
    memset(skin, 0, sizeof(RpSkin));
    if (RwStreamReadInt32(stream, (RwInt32 *)&skinInfo, sizeof(RwUInt32)) == NULL) {
        return NULL;
    }
    skin->numBones = skinInfo & 0xFF;
    skin->numBoneIds = (skinInfo >> 8) & 0xFF;
    skin->maxNumWeightsForVertex = (skinInfo >> 16) & 0xFF;
    numVertices = geometry->numVertices;

    /* the rest of the chunk, after the platform and the counts */
    size -= 8;
    if (skin->maxNumWeightsForVertex > 1) {
        skin->weights = RwMalloc(size + 5, rwMEMHINT_SKIN);
        skin->indices = skin->weights + skin->maxNumWeightsForVertex * numVertices;
        skin->indices = (RwUInt8 *)(((RwUInt32)skin->indices + 3) & ~3);
        skin->skinToBoneMatrices =
            (RwMatrix *)(skin->indices + skin->maxNumWeightsForVertex * numVertices);
        skin->skinToBoneMatrices = (RwMatrix *)(((RwUInt32)skin->skinToBoneMatrices + 3) & ~3);
        skin->boneIds = (RwUInt8 *)(skin->skinToBoneMatrices + skin->numBones);

        size = skin->numBoneIds;
        if (RwStreamRead(stream, skin->boneIds, size) != size) {
            return NULL;
        }
        size = skin->maxNumWeightsForVertex * numVertices;
        if (RwStreamRead(stream, skin->indices, size) != size) {
            return NULL;
        }
        size = skin->maxNumWeightsForVertex * numVertices;
        if (RwStreamRead(stream, skin->weights, size) != size) {
            return NULL;
        }
        size = skin->numBones * sizeof(RwMatrix);
        if (RwStreamRead(stream, skin->skinToBoneMatrices, size) != size) {
            return NULL;
        }
    } else {
        skin->weights = RwMalloc(size + 3, rwMEMHINT_SKIN);
        skin->skinToBoneMatrices = (RwMatrix *)skin->weights;
        skin->skinToBoneMatrices = (RwMatrix *)(((RwUInt32)skin->skinToBoneMatrices + 3) & ~3);
        skin->boneIds = (RwUInt8 *)(skin->skinToBoneMatrices + skin->numBones);

        size = skin->numBoneIds;
        if (RwStreamRead(stream, skin->boneIds, size) != size) {
            return NULL;
        }
        size = skin->numBones * sizeof(RwMatrix);
        if (RwStreamRead(stream, skin->skinToBoneMatrices, size) != size) {
            return NULL;
        }
    }

    if (_rpSkinSplitDataStreamRead(stream, skin) == NULL) {
        return NULL;
    }
    RpSkinGeometrySetSkin(geometry, skin);
    return stream;
}

/* The size of an atomic's skin chunk: none, but the atomic's bind-pose buffers are given back to
 * its instanced data first */
RwInt32 _rpSkinAtomicNativeSize(const RpAtomic *atomic) {
    SkinAtomicData *atomicData = RPSKINATOMICGETDATA(atomic);

    if (atomicData->positions != NULL) {
        RpGameCubeInstanceData *vbHeader = (RpGameCubeInstanceData *)(atomic->repEntry + 1);

        SKINVERTEXBUFFERENTRY(vbHeader->vertexDescriptors[0].data)->ownerRef = NULL;
        vbHeader->vertexDescriptors[0].data = atomicData->positions;
        if (atomic->geometry->flags & rpGEOMETRYNORMALS) {
            vbHeader->vertexDescriptors[1].data = atomicData->normals;
        }
        atomic->repEntry->destroyNotify = _rxGCResEntryWaitDone;
        atomicData->positions = NULL;
        atomicData->normals = NULL;
    }
    return 0;
}
