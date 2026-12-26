/* RenderWare skinning plugin (plugin ID 0x116): skins, the engine, atomic and geometry plugin data,
 * the skin stream format, and the plugin attachment. */
#include "rw/rpmatfx.h"
#include "rw/rpskin.h"
#include <stdint.h>
#include <string.h>

#define rpID_TOONPLUGIN 0x12E /* (inferred) */

static RwFreeList _rpSkinFreeList;
static RwInt32 _rpSkinFreeListBlockSize = 20;     /* skins per free list block */
static RwInt32 _rpSkinFreeListPreallocBlocks = 1; /* free list blocks allocated up front */

/* Whether the material effects plugin is attached to the engine */
static RwBool MatfxPluginIsAttached(void) {
    return RwEngineGetPluginOffset(rpID_MATFXPLUGIN) != -1;
}

/* Whether the toon plugin is attached to the engine */
static RwBool ToonPluginIsAttached(void) {
    return RwEngineGetPluginOffset(rpID_TOONPLUGIN) != -1;
}

/* Puts a skinned atomic in the skin pipeline of a type, or in the generic one when the plugin that
 * the type needs is not attached */
static RpAtomic *SkinAtomicAttachBestPipeForAttachedPlugins(RpAtomic *atomic, RpSkinType type) {
    if (!MatfxPluginIsAttached() && type == rpSKINTYPEMATFX) {
        type = rpSKINTYPEGENERIC;
    } else if (!ToonPluginIsAttached() && type == rpSKINTYPETOON) {
        type = rpSKINTYPEGENERIC;
    }
    return _rpSkinPipelinesAttach(atomic, type);
}

/* Puts an atomic whose geometry has a skin in the skin pipeline of a type (no caller uses the
 * result, so what an atomic without a skin gives is inferred) */
static RpAtomic *SkinAtomicSetup(RpAtomic *atomic, RpSkinType type) {
    RpGeometry *geometry = atomic->geometry;
    RpSkin *skin;
    RpAtomic *success = NULL;

    if (geometry != NULL) {
        skin = RpSkinGeometryGetSkin(geometry);
        if (skin != NULL) {
            success = SkinAtomicAttachBestPipeForAttachedPlugins(atomic, type);
        }
    }
    return success;
}

/* Counts the most weights (up to four) that any vertex uses. The weights are compared with 0 as
 * integers. */
static void SkinFindMaxWeights(RpSkin *skin, RwMatrixWeights *matrixWeights, RwUInt32 numVertices) {
    RwUInt32 i;
    RwUInt32 j;

    skin->vertexMaps.maxWeights = 1;
    for (i = 0; i < numVertices; i++) {
        for (j = skin->vertexMaps.maxWeights; j < 4; j++) {
            if (((RwUInt32 *)&matrixWeights[i])[j] == 0) {
                break;
            }
            skin->vertexMaps.maxWeights++;
            if (skin->vertexMaps.maxWeights == 4) {
                return;
            }
        }
    }
}

/* Collects the bones that the vertices use */
static void SkinFindNumUsedBones(RpSkin *skin, RwUInt32 *indices, RwMatrixWeights *weights,
                                 RwUInt8 *usedBoneList, RwUInt32 *numUsedBones,
                                 RwUInt32 numVertices) {
    RwUInt32 i;
    RwUInt32 j;
    RwUInt32 k;

    *numUsedBones = 0;
    for (i = 0; i < numVertices; i++) {
        for (j = 0; j < skin->vertexMaps.maxWeights; j++) {
            if (((RwUInt32 *)&weights[i])[j] != 0) {
                RwUInt32 index = (indices[i] >> (j * 8)) & 0xFF;
                RwBool newBone = TRUE;

                for (k = 0; k < *numUsedBones; k++) {
                    if (index == usedBoneList[k]) {
                        newBone = FALSE;
                        break;
                    }
                }
                if (newBone) {
                    usedBoneList[*numUsedBones] = index;
                    (*numUsedBones)++;
                }
            }
        }
    }
}

/* Allocates a skin's data and fills it in */
static RwBool SkinCreateSkinData(RpSkin *skin, RwUInt32 numBones, RwUInt32 numUsedBones,
                                 RwUInt32 numVertices, RwUInt8 *usedBoneList,
                                 RwMatrixWeights *vertexWeights, RwUInt32 *vertexIndices,
                                 RwMatrix *inverseMatrices) {
    RwUInt32 size;

    /* the used bones, then 16-byte aligned matrices, then the indices and weights */
    size = numVertices * (sizeof(RwUInt32) + sizeof(RwMatrixWeights)) +
           numBones * sizeof(RwMatrix) + numUsedBones + 15;
    skin->unaligned = RwMalloc(size, rwMEMHINT_SKIN);
    if (skin->unaligned == NULL) {
        return FALSE;
    }
    memset(skin->unaligned, 0, size);
    skin->boneData.numBones = numBones;
    skin->boneData.numUsedBones = numUsedBones;
    skin->boneData.usedBoneList = skin->unaligned;
    skin->boneData.invBoneToSkinMat =
        (RwMatrix *)(((uintptr_t)skin->boneData.usedBoneList + numUsedBones + 15) & ~(uintptr_t)15);
    skin->vertexMaps.matrixIndices = (RwUInt32 *)(skin->boneData.invBoneToSkinMat + numBones);
    skin->vertexMaps.matrixWeights =
        (RwMatrixWeights *)(skin->vertexMaps.matrixIndices + numVertices);

    /* (sic) When the caller of SkinCreate passes the number of used bones, nothing has filled its
     * list, and this copies uninitialised bytes into the skin. The original does that, too. */
    if (usedBoneList != NULL && numUsedBones != 0) {
        RwUInt32 size = numUsedBones * sizeof(RwUInt8);

        memcpy(skin->boneData.usedBoneList, usedBoneList, size);
    }
    if (inverseMatrices != NULL) {
        RwUInt32 iBone = skin->boneData.numBones;

        while (iBone-- != 0) {
            skin->boneData.invBoneToSkinMat[iBone] = inverseMatrices[iBone];
        }
    }
    if (vertexIndices != NULL) {
        RwUInt32 size = numVertices * sizeof(RwUInt32);

        memcpy(skin->vertexMaps.matrixIndices, vertexIndices, size);
    }
    if (vertexWeights != NULL) {
        RwUInt32 size = numVertices * sizeof(RwMatrixWeights);

        memcpy(skin->vertexMaps.matrixWeights, vertexWeights, size);
    }
    return TRUE;
}

/* Creates a skin. Without numBonesUsed the bones that the vertices use are collected; without
 * maxWeights the most weights any vertex uses (up to four) is counted. */
static RpSkin *SkinCreate(RwUInt32 numVertices, RwUInt32 numBones, RwUInt32 numBonesUsed,
                          RwUInt32 maxWeights, RwMatrixWeights *vertexWeights,
                          RwUInt32 *vertexIndices, RwMatrix *inverseMatrices) {
    RwUInt8 usedBoneList[256];
    RpSkin *skin;

    skin = RwFreeListAlloc(_rpSkinGlobals.freeList, rwMEMHINT_SKIN);
    memset(skin, 0, sizeof(RpSkin));

    if (maxWeights == 0) {
        SkinFindMaxWeights(skin, vertexWeights, numVertices);
    }
    if (numBonesUsed == 0) {
        SkinFindNumUsedBones(skin, vertexIndices, vertexWeights, usedBoneList, &numBonesUsed,
                             numVertices);
    }
    if (!SkinCreateSkinData(skin, numBones, numBonesUsed, numVertices, usedBoneList, vertexWeights,
                            vertexIndices, inverseMatrices)) {
        RwFreeListFree(_rpSkinGlobals.freeList, skin);
        return NULL;
    }
    return skin;
}

/* Engine plugin constructor: on first use, opens the pipelines for the plugins present and creates
 * the skin free list and the matrix cache */
static void *SkinOpen(void *instance, RwInt32 offsetInObject, RwInt32 sizeInObject) {
    RwUInt32 pipes;
    RwUInt32 size;

    if (_rpSkinGlobals.module.numInstances == 0) {
        pipes = SKINPIPELINEOPENGENERIC;
        if (MatfxPluginIsAttached()) {
            pipes |= SKINPIPELINEOPENMATFX;
        }
        if (ToonPluginIsAttached()) {
            pipes |= SKINPIPELINEOPENTOON;
        }
        _rpSkinPipelinesCreate(pipes);

        _rpSkinGlobals.freeList = RwFreeListCreateAndPreallocateSpace(
            sizeof(RpSkin), _rpSkinFreeListBlockSize, 4, _rpSkinFreeListPreallocBlocks,
            &_rpSkinFreeList, rwMEMHINTDUR_GLOBAL | rpID_SKINPLUGIN);
        size = 256 * sizeof(RwMatrix) + 15;
        _rpSkinGlobals.matrixCache.unaligned =
            RwMalloc(size, rwMEMHINTDUR_GLOBAL | rpID_SKINPLUGIN);
        memset(_rpSkinGlobals.matrixCache.unaligned, 0, size);
        _rpSkinGlobals.matrixCache.aligned =
            (RwMatrix *)(((uintptr_t)_rpSkinGlobals.matrixCache.unaligned + 15) & ~(uintptr_t)15);
    }
    _rpSkinGlobals.module.numInstances++;
    return instance;
}

/* Engine plugin destructor: on last use, closes the pipelines and frees the free list and the
 * matrix cache */
static void *SkinClose(void *instance, RwInt32 offset, RwInt32 size) {
    if (--_rpSkinGlobals.module.numInstances == 0) {
        _rpSkinPipelinesDestroy();
        RwFreeListDestroy(_rpSkinGlobals.freeList);
        _rpSkinGlobals.freeList = NULL;
        RwFree(_rpSkinGlobals.matrixCache.unaligned);
        _rpSkinGlobals.matrixCache.unaligned = NULL;
    }
    return instance;
}

/* Geometry plugin constructor */
static void *SkinGeometryConstructor(void *object, RwInt32 offset, RwInt32 size) {
    RPSKINGEOMETRYGETDATA(object) = NULL;
    return object;
}

/* Geometry plugin destructor */
static void *SkinGeometryDestructor(void *object, RwInt32 offset, RwInt32 size) {
    RpGeometry *geometry = object;
    RpSkin *skin = RPSKINGEOMETRYGETDATA(geometry);

    if (skin != NULL) {
        _rpSkinDeinitialize(geometry);
        RPSKINGEOMETRYGETDATA(geometry) = RpSkinDestroy(skin);
    }
    return object;
}

/* Geometry plugin copy: skins are not copied */
static void *SkinGeometryCopy(void *dstObject, const void *srcObject, RwInt32 offset,
                              RwInt32 size) {
    return dstObject;
}

/* Atomic plugin constructor */
static void *SkinAtomicConstructor(void *object, RwInt32 offset, RwInt32 size) {
    RpAtomic *atomic = object;
    SkinAtomicData *atomicData = RPSKINATOMICGETDATA(atomic);

    memset(atomicData, 0, sizeof(SkinAtomicData));
    return object;
}

/* Atomic plugin destructor */
static void *SkinAtomicDestructor(void *object, RwInt32 offset, RwInt32 size) {
    RpAtomic *atomic = object;
    SkinAtomicData *atomicData = RPSKINATOMICGETDATA(atomic);

    if (atomicData->hierarchy != NULL) {
        atomicData->hierarchy = NULL;
    }
    return object;
}

/* Atomic plugin copy: shares the hierarchy */
static void *SkinAtomicCopy(void *dstObject, const void *srcObject, RwInt32 offset, RwInt32 size) {
    const RpAtomic *srcAtomic = srcObject;
    const SkinAtomicData *srcAtomicData = RPSKINATOMICGETDATA(srcAtomic);
    RpAtomic *dstAtomic = dstObject;
    SkinAtomicData *dstAtomicData = RPSKINATOMICGETDATA(dstAtomic);

    dstAtomicData->hierarchy = srcAtomicData->hierarchy;
    return dstObject;
}

/* Puts a loaded skinned atomic in the skin pipeline that suits its other plugins */
static RwBool SkinAtomicAlways(void *object, RwInt32 offset, RwInt32 size) {
    RpSkinType type = rpSKINTYPEGENERIC;
    RpAtomic *atomic = object;

    if (MatfxPluginIsAttached() &&
        *RWPLUGINOFFSET(RwUInt8, atomic, RpAtomicGetPluginOffset(rpID_MATFXPLUGIN)) != 0) {
        type = rpSKINTYPEMATFX;
    }
    SkinAtomicSetup(atomic, type);
    return TRUE;
}

/* Puts a loaded skinned atomic in the skin pipeline given by its rights */
static RwBool SkinAtomicRights(void *object, RwInt32 offset, RwInt32 size, RwUInt32 extraData) {
    RpAtomic *atomic = object;
    RpSkinType type = extraData;

    SkinAtomicSetup(atomic, type);
    return TRUE;
}

/* The size of a geometry's skin in the stream */
static RwInt32 SkinGeometrySize(const void *object, RwInt32 offset, RwInt32 sizeInObject) {
    const RpGeometry *geometry = object;
    const RpSkin *skin = RPSKINGEOMETRYGETDATA(geometry);
    RwInt32 size = 0;

    if (skin != NULL) {
        if (!(geometry->flags & rpGEOMETRYNATIVE)) {
            RwUInt32 numVertices = geometry->numVertices;

            size = sizeof(RwUInt32);
            size += skin->boneData.numUsedBones;
            size += numVertices * sizeof(RwUInt32);
            size += numVertices * sizeof(RwMatrixWeights);
            size += skin->boneData.numBones * sizeof(RwMatrix);
            size += _rpSkinSplitDataStreamGetSize(skin);
        } else {
            size = _rpSkinGeometryNativeSize(geometry);
        }
    }
    return size;
}

/* Writes a geometry's skin: the bone counts, the used bones, the vertex indices and weights, the
 * matrices and the split data */
static RwStream *SkinGeometryWrite(RwStream *stream, RwInt32 length, const void *object,
                                   RwInt32 offset, RwInt32 size) {
    const RpGeometry *geometry = object;
    const RpSkin *skin = RPSKINGEOMETRYGETDATA(geometry);
    RwUInt32 skinInfo;
    RwUInt32 numVertices;
    RwStream *success;

    if (skin != NULL) {
        if (!(geometry->flags & rpGEOMETRYNATIVE)) {
            skinInfo = ((skin->vertexMaps.maxWeights & 0xFF) << 16) |
                       ((skin->boneData.numUsedBones & 0xFF) << 8) |
                       (skin->boneData.numBones & 0xFF);
            numVertices = geometry->numVertices;
            success = RwStreamWriteInt32(stream, (RwInt32 *)&skinInfo, sizeof(RwUInt32));
            if (success == NULL) {
                return NULL;
            }
            success =
                RwStreamWrite(stream, skin->boneData.usedBoneList, skin->boneData.numUsedBones);
            if (success == NULL) {
                return NULL;
            }
            success = RwStreamWriteInt32(stream, (RwInt32 *)skin->vertexMaps.matrixIndices,
                                         numVertices * sizeof(RwUInt32));
            if (success == NULL) {
                return NULL;
            }
            success = RwStreamWriteReal(stream, &skin->vertexMaps.matrixWeights->w0,
                                        numVertices * sizeof(RwMatrixWeights));
            if (success == NULL) {
                return NULL;
            }
            success = RwStreamWriteReal(stream, &skin->boneData.invBoneToSkinMat->right.x,
                                        skin->boneData.numBones * sizeof(RwMatrix));
            if (success == NULL) {
                return NULL;
            }
            success = _rpSkinSplitDataStreamWrite(stream, skin);
            if (success == NULL) {
                return NULL;
            }
        } else {
            success = _rpSkinGeometryNativeWrite(stream, geometry);
            if (success == NULL) {
                return NULL;
            }
        }
    }
    return stream;
}

/* Reads a geometry's skin */
static RwStream *SkinGeometryRead(RwStream *stream, RwInt32 length, void *object, RwInt32 offset,
                                  RwInt32 sizeInObject) {
    RpGeometry *geometry = object;
    RwUInt32 skinInfo;
    RwUInt32 maxWeights;
    RwUInt32 numBones;
    RwUInt32 numUsedBones;
    RwUInt32 numVertices;
    RpSkin *skin;
    RwStream *success;
    RwUInt32 size;

    if (!(geometry->flags & rpGEOMETRYNATIVE)) {
        success = RwStreamReadInt32(stream, (RwInt32 *)&skinInfo, sizeof(RwUInt32));
        if (success == NULL) {
            return NULL;
        }
        numVertices = geometry->numVertices;
        numBones = skinInfo & 0xFF;
        numUsedBones = (skinInfo >> 8) & 0xFF;
        maxWeights = (skinInfo >> 16) & 0xFF;
        skin = SkinCreate(numVertices, numBones, numUsedBones, maxWeights, NULL, NULL, NULL);
        if (skin == NULL) {
            return NULL;
        }
        size = RwStreamRead(stream, skin->boneData.usedBoneList, numUsedBones);
        if (numUsedBones != size) {
            return NULL;
        }
        success = RwStreamReadInt32(stream, (RwInt32 *)skin->vertexMaps.matrixIndices,
                                    numVertices * sizeof(RwUInt32));
        if (success == NULL) {
            return NULL;
        }
        success = RwStreamReadReal(stream, &skin->vertexMaps.matrixWeights->w0,
                                   numVertices * sizeof(RwMatrixWeights));
        if (success == NULL) {
            return NULL;
        }
        skin->vertexMaps.maxWeights = maxWeights;
        success = RwStreamReadReal(stream, &skin->boneData.invBoneToSkinMat->right.x,
                                   skin->boneData.numBones * sizeof(RwMatrix));
        if (success == NULL) {
            return NULL;
        }
        success = _rpSkinSplitDataStreamRead(stream, skin);
        if (success == NULL) {
            return NULL;
        }
        RpSkinGeometrySetSkin(geometry, skin);
    } else {
        success = _rpSkinGeometryNativeRead(stream, geometry);
        if (success == NULL) {
            return NULL;
        }
    }
    return stream;
}

/* Reads an atomic's skin chunk. Old files stored the skin with the atomic: it is read into the
 * geometry when that has no skin yet, otherwise the chunk is skipped. */
static RwStream *SkinAtomicRead(RwStream *stream, RwInt32 length, void *object, RwInt32 offset,
                                RwInt32 sizeInObject) {
    RpAtomic *atomic = object;
    RpGeometry *geometry = atomic->geometry;
    RpSkin *skin;
    RwStream *success;
    RwUInt32 numBones;
    RwUInt32 numVertices;
    RwUInt32 iBone;

    skin = RpSkinGeometryGetSkin(geometry);
    if (skin == NULL) {
        success = RwStreamReadInt32(stream, (RwInt32 *)&numBones, sizeof(RwUInt32));
        if (success == NULL) {
            return NULL;
        }
        numVertices = geometry->numVertices;
        skin = SkinCreate(numVertices, numBones, numBones, 4, NULL, NULL, NULL);
        success = RwStreamSkip(stream, sizeof(RwUInt32));
        if (success == NULL) {
            return NULL;
        }
        success = RwStreamReadInt32(stream, (RwInt32 *)skin->vertexMaps.matrixIndices,
                                    numVertices * sizeof(RwUInt32));
        if (success == NULL) {
            return NULL;
        }
        success = RwStreamReadReal(stream, &skin->vertexMaps.matrixWeights->w0,
                                   numVertices * sizeof(RwMatrixWeights));
        if (success == NULL) {
            return NULL;
        }
        for (iBone = 0; iBone < skin->boneData.numBones; iBone++) {
            /* each matrix follows a bone's flags, index and parent */
            success = RwStreamSkip(stream, 12);
            if (success == NULL) {
                return NULL;
            }
            success = RwStreamReadReal(stream, &skin->boneData.invBoneToSkinMat[iBone].right.x,
                                       sizeof(RwMatrix));
            if (success == NULL) {
                return NULL;
            }
        }

        SkinFindMaxWeights(skin, skin->vertexMaps.matrixWeights, numVertices);
        SkinFindNumUsedBones(skin, skin->vertexMaps.matrixIndices, skin->vertexMaps.matrixWeights,
                             skin->boneData.usedBoneList, &skin->boneData.numUsedBones,
                             numVertices);
        RpSkinGeometrySetSkin(geometry, skin);
    } else {
        success = RwStreamSkip(stream, sizeInObject);
        if (success == NULL) {
            return NULL;
        }
    }
    return stream;
}

/* Writes an atomic's skin chunk: skins are written with their geometry */
static RwStream *SkinAtomicWrite(RwStream *stream, RwInt32 length, const void *object,
                                 RwInt32 offset, RwInt32 size) {
    return stream;
}

/* The size of an atomic's skin chunk */
static RwInt32 SkinAtomicGetSize(const void *object, RwInt32 offsetInObject, RwInt32 sizeInObject) {
    RwInt32 size = _rpSkinAtomicNativeSize(object);

    return size;
}

/* Attaches the plugin to the engine, atomics and geometries */
RwBool RpSkinPluginAttach(void) {
    _rpSkinGlobals.engineOffset = RwEngineRegisterPlugin(0, rpID_SKINPLUGIN, SkinOpen, SkinClose);
    _rpSkinGlobals.atomicOffset =
        RpAtomicRegisterPlugin(sizeof(SkinAtomicData), rpID_SKINPLUGIN, SkinAtomicConstructor,
                               SkinAtomicDestructor, SkinAtomicCopy);
    RpAtomicRegisterPluginStream(rpID_SKINPLUGIN, SkinAtomicRead, SkinAtomicWrite,
                                 SkinAtomicGetSize);
    RpAtomicSetStreamAlwaysCallBack(rpID_SKINPLUGIN, SkinAtomicAlways);
    RpAtomicSetStreamRightsCallBack(rpID_SKINPLUGIN, SkinAtomicRights);
    _rpSkinGlobals.geometryOffset =
        RpGeometryRegisterPlugin(sizeof(RpSkin *), rpID_SKINPLUGIN, SkinGeometryConstructor,
                                 SkinGeometryDestructor, SkinGeometryCopy);
    RpGeometryRegisterPluginStream(rpID_SKINPLUGIN, SkinGeometryRead, SkinGeometryWrite,
                                   SkinGeometrySize);
    return TRUE;
}

/* Sets the hierarchy that animates a skinned atomic */
RpAtomic *RpSkinAtomicSetHAnimHierarchy(RpAtomic *atomic, RpHAnimHierarchy *hierarchy) {
    SkinAtomicData *atomicData = RPSKINATOMICGETDATA(atomic);

    atomicData->hierarchy = hierarchy;
    return atomic;
}

/* The skin of a geometry */
RpSkin *RpSkinGeometryGetSkin(RpGeometry *geometry) {
    RpSkin *skin = RPSKINGEOMETRYGETDATA(geometry);

    return skin;
}

/* Sets the skin of a geometry, releasing the previous one's instance data and instancing the new
 * one */
RpGeometry *RpSkinGeometrySetSkin(RpGeometry *geometry, RpSkin *skin) {
    RpSkin *oldSkin = RPSKINGEOMETRYGETDATA(geometry);

    if (skin != oldSkin) {
        if (oldSkin != NULL) {
            _rpSkinDeinitialize(geometry);
        }
        RPSKINGEOMETRYGETDATA(geometry) = skin;
        if (skin != NULL && _rpSkinInitialize(geometry) == NULL) {
            return NULL;
        }
    }
    return geometry;
}

/* Destroys a skin */
RpSkin *RpSkinDestroy(RpSkin *skin) {
    if (skin->unaligned != NULL) {
        RwFree(skin->unaligned);
    }
    _rpSkinSplitDataDestroy(skin);
    RwFreeListFree(_rpSkinGlobals.freeList, skin);
    return NULL;
}

/* The bone indices of a skin's vertices */
RwUInt32 *RpSkinGetVertexBoneIndices(RpSkin *skin) {
    return skin->vertexMaps.matrixIndices;
}
