/* RenderWare skinning plugin (plugin ID 0x116), GameCube: the stream format of a skin's native data
 * (the byte weights and indices the kernels read). */
#include "rw/rpskin.h"
#include <stdint.h>
#include <string.h>

/* The size of a native skin in the stream. The bind-pose buffers go back to the geometry's
 * instanced data first, which the generic instancing then owns. */
RwInt32 _rpSkinGeometryNativeSize(const RpGeometry *geometry) {
    RwInt32 size;
    RpSkin *skin = RPSKINGEOMETRYGETDATA(geometry);

    /* the struct chunk header, the platform and the counts, then the used bones */
    size = skin->boneData.numUsedBones + 20;
    if (skin->vertexMaps.maxWeights > 1) {
        size += geometry->numVertices * (skin->vertexMaps.maxWeights * 2);
    }
    size += skin->boneData.numBones * sizeof(RwMatrix);
    if (skin->platformData.vertices != NULL) {
        RxGameCubeVertexBuffer *vbHeader = (RxGameCubeVertexBuffer *)(geometry->repEntry + 1);

        SKINVERTEXBUFFERENTRY(vbHeader->attr[0].array)->ownerRef = NULL;
        vbHeader->attr[0].array = skin->platformData.vertices;
        if (geometry->flags & rpGEOMETRYNORMALS) {
            vbHeader->attr[1].array = skin->platformData.normals;
        }
        geometry->repEntry->destroyNotify = _rxGCResEntryWaitDone;
        skin->platformData.vertices = NULL;
        skin->platformData.normals = NULL;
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
    maxWeights = skin->vertexMaps.maxWeights;
    skinInfo = ((maxWeights & 0xFF) << 16) | ((skin->boneData.numUsedBones & 0xFF) << 8) |
               (skin->boneData.numBones & 0xFF);
    if (RwStreamWriteInt32(stream, (RwInt32 *)&skinInfo, sizeof(RwUInt32)) == NULL) {
        return NULL;
    }
    if (RwStreamWrite(stream, skin->boneData.usedBoneList, skin->boneData.numUsedBones) == NULL) {
        return NULL;
    }
    if (skin->vertexMaps.maxWeights > 1) {
        size = maxWeights * numVertices;
        if (RwStreamWrite(stream, skin->platformData.indices, size) == NULL) {
            return NULL;
        }
        if (RwStreamWrite(stream, skin->platformData.weights, size) == NULL) {
            return NULL;
        }
    }
    if (RwStreamWrite(stream, skin->boneData.invBoneToSkinMat,
                      skin->boneData.numBones * sizeof(RwMatrix)) == NULL) {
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
    skin->boneData.numBones = skinInfo & 0xFF;
    skin->boneData.numUsedBones = (skinInfo >> 8) & 0xFF;
    skin->vertexMaps.maxWeights = (skinInfo >> 16) & 0xFF;
    numVertices = geometry->numVertices;

    /* the rest of the chunk, after the platform and the counts */
    size -= 8;
    if (skin->vertexMaps.maxWeights > 1) {
        skin->platformData.weights = RwMalloc(size + 5, rwMEMHINT_SKIN);
        skin->platformData.indices =
            skin->platformData.weights + skin->vertexMaps.maxWeights * numVertices;
        skin->platformData.indices =
            (RwUInt8 *)(((uintptr_t)skin->platformData.indices + 3) & ~(uintptr_t)3);
        skin->boneData.invBoneToSkinMat =
            (RwMatrix *)(skin->platformData.indices + skin->vertexMaps.maxWeights * numVertices);
        skin->boneData.invBoneToSkinMat =
            (RwMatrix *)(((uintptr_t)skin->boneData.invBoneToSkinMat + 3) & ~(uintptr_t)3);
        skin->boneData.usedBoneList =
            (RwUInt8 *)(skin->boneData.invBoneToSkinMat + skin->boneData.numBones);

        size = skin->boneData.numUsedBones;
        if (RwStreamRead(stream, skin->boneData.usedBoneList, size) != size) {
            return NULL;
        }
        size = skin->vertexMaps.maxWeights * numVertices;
        if (RwStreamRead(stream, skin->platformData.indices, size) != size) {
            return NULL;
        }
        size = skin->vertexMaps.maxWeights * numVertices;
        if (RwStreamRead(stream, skin->platformData.weights, size) != size) {
            return NULL;
        }
        size = skin->boneData.numBones * sizeof(RwMatrix);
        if (RwStreamRead(stream, skin->boneData.invBoneToSkinMat, size) != size) {
            return NULL;
        }
    } else {
        skin->platformData.weights = RwMalloc(size + 3, rwMEMHINT_SKIN);
        skin->boneData.invBoneToSkinMat = (RwMatrix *)skin->platformData.weights;
        skin->boneData.invBoneToSkinMat =
            (RwMatrix *)(((uintptr_t)skin->boneData.invBoneToSkinMat + 3) & ~(uintptr_t)3);
        skin->boneData.usedBoneList =
            (RwUInt8 *)(skin->boneData.invBoneToSkinMat + skin->boneData.numBones);

        size = skin->boneData.numUsedBones;
        if (RwStreamRead(stream, skin->boneData.usedBoneList, size) != size) {
            return NULL;
        }
        size = skin->boneData.numBones * sizeof(RwMatrix);
        if (RwStreamRead(stream, skin->boneData.invBoneToSkinMat, size) != size) {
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

    if (atomicData->platformData.vertices != NULL) {
        RxGameCubeVertexBuffer *vbHeader = (RxGameCubeVertexBuffer *)(atomic->repEntry + 1);

        SKINVERTEXBUFFERENTRY(vbHeader->attr[0].array)->ownerRef = NULL;
        vbHeader->attr[0].array = atomicData->platformData.vertices;
        if (atomic->geometry->flags & rpGEOMETRYNORMALS) {
            vbHeader->attr[1].array = atomicData->platformData.normals;
        }
        atomic->repEntry->destroyNotify = _rxGCResEntryWaitDone;
        atomicData->platformData.vertices = NULL;
        atomicData->platformData.normals = NULL;
    }
    return 0;
}
