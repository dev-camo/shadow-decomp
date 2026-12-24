/* RenderWare skinning plugin: the split data of a skin, which divides its meshes so that each batch
 * uses a limited number of bones, and its stream format. */
#include "rw/rpskin.h"
#include <string.h>

/* Allocates the split data of a skin. The compiler expanded this function in
 * _rpSkinSplitDataStreamRead. A debug build of another GameCube game with this version of the
 * library has it as a function of its own, with this name and these parameters. It is not static
 * there; this game has no copy of it. */
static inline RpSkin *_rpSkinSplitDataCreate(RpSkin *skin, RwUInt32 boneLimit, RwUInt32 numMatrices,
                                             RwUInt32 numMeshes, RwUInt32 numRLE) {
    RwUInt32 size;
    SkinSplitData *skinSplitData = &skin->skinSplitData;

    _rpSkinSplitDataDestroy(skin);
    size = numMatrices + numMeshes * (2 * sizeof(RwUInt8)) + numRLE * (2 * sizeof(RwUInt8));

    skinSplitData->matrixRemapIndices = RwMalloc(size, rwMEMHINT_SKIN);
    if (skinSplitData->matrixRemapIndices == NULL) {
        return NULL;
    }
    memset(skinSplitData->matrixRemapIndices, 0, size);
    skinSplitData->boneLimit = boneLimit;
    skinSplitData->numMeshes = numMeshes;
    skinSplitData->numRLE = numRLE;
    skinSplitData->meshRLECount = skinSplitData->matrixRemapIndices + numMatrices;
    skinSplitData->meshRLE = skinSplitData->meshRLECount + numMeshes * 2;
    return skin;
}

/* Destroys the split data of a skin */
RwBool _rpSkinSplitDataDestroy(RpSkin *skin) {
    SkinSplitData *skinSplitData = &skin->skinSplitData;

    if (skinSplitData->matrixRemapIndices != NULL) {
        RwFree(skinSplitData->matrixRemapIndices);
    }
    skinSplitData->boneLimit = 0;
    skinSplitData->numMeshes = 0;
    skinSplitData->numRLE = 0;
    skinSplitData->matrixRemapIndices = NULL;
    skinSplitData->meshRLECount = NULL;
    skinSplitData->meshRLE = NULL;
    return TRUE;
}

/* Writes the split data of a skin */
RwStream *_rpSkinSplitDataStreamWrite(RwStream *stream, const RpSkin *skin) {
    RwInt32 streamSize;
    const SkinSplitData *skinSplitData = &skin->skinSplitData;

    if (RwStreamWriteInt32(stream, (const RwInt32 *)&skinSplitData->boneLimit, sizeof(RwInt32)) ==
        NULL) {
        return NULL;
    }
    if (RwStreamWriteInt32(stream, (const RwInt32 *)&skinSplitData->numMeshes, sizeof(RwInt32)) ==
        NULL) {
        return NULL;
    }
    if (RwStreamWriteInt32(stream, (const RwInt32 *)&skinSplitData->numRLE, sizeof(RwInt32)) ==
        NULL) {
        return NULL;
    }
    if (skin->skinSplitData.numMeshes != 0) {
        streamSize =
            skin->boneData.numBones + skinSplitData->numMeshes * 2 + skinSplitData->numRLE * 2;
        if (RwStreamWrite(stream, skinSplitData->matrixRemapIndices, streamSize) == NULL) {
            return NULL;
        }
    }
    return stream;
}

/* Reads the split data of a skin */
RwStream *_rpSkinSplitDataStreamRead(RwStream *stream, RpSkin *skin) {
    RwInt32 numMeshes;
    RwInt32 numRLE;
    RwInt32 boneLimit;
    RwInt32 streamSize;
    SkinSplitData *skinSplitData = &skin->skinSplitData;

    if (RwStreamReadInt32(stream, &boneLimit, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
    if (RwStreamReadInt32(stream, &numMeshes, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
    if (RwStreamReadInt32(stream, &numRLE, sizeof(RwInt32)) == NULL) {
        return NULL;
    }

    if (numMeshes > 0) {
        if (_rpSkinSplitDataCreate(skin, boneLimit, skin->boneData.numBones, numMeshes, numRLE) ==
            NULL) {
            return NULL;
        }
        streamSize =
            skin->boneData.numBones + skinSplitData->numMeshes * 2 + skinSplitData->numRLE * 2;
        if (RwStreamRead(stream, skinSplitData->matrixRemapIndices, streamSize) == 0) {
            /* (sic) frees the split data itself rather than its block */
            RwFree(skinSplitData);
            return NULL;
        }
    }
    return stream;
}

/* The size of a skin's split data in the stream */
RwInt32 _rpSkinSplitDataStreamGetSize(const RpSkin *skin) {
    RwUInt32 streamSize = 3 * sizeof(RwInt32);

    if (skin->skinSplitData.numMeshes != 0) {
        streamSize += skin->boneData.numBones + skin->skinSplitData.numMeshes * 2 +
                      skin->skinSplitData.numRLE * 2;
    }
    return streamSize;
}
