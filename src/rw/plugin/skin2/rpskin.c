/* RenderWare skinning plugin (plugin ID 0x116): skins, the engine, atomic and geometry plugin data,
 * the skin stream format, and the plugin attachment. */
#include "rw/rpmatfx.h"
#include "rw/rpskin.h"
#include <string.h>

#define rpID_TOONPLUGIN 0x12E /* (inferred) */

static RwFreeList lbl_805E1538;   /* the skin free list */
static RwInt32 lbl_805EDD80 = 20; /* skins per free list block */
static RwInt32 lbl_805EDD84 = 1;  /* free list blocks allocated up front */

/* The compiler expanded the static inline functions of this file in their callers. A debug build of
 * another GameCube game with this version of the library has each of them as a function of its own,
 * with this name and these parameters. */

/* Whether the material effects plugin is attached to the engine */
static inline RwBool MatfxPluginIsAttached(void) {
    return RwEngineGetPluginOffset(rpID_MATFXPLUGIN) != -1;
}

/* Whether the toon plugin is attached to the engine */
static inline RwBool ToonPluginIsAttached(void) {
    return RwEngineGetPluginOffset(rpID_TOONPLUGIN) != -1;
}

/* Puts a skinned atomic in the skin pipeline of a type, or in the generic one when the plugin that
 * the type needs is not attached */
static inline RpAtomic *SkinAtomicAttachBestPipeForAttachedPlugins(RpAtomic *atomic, RwInt32 type) {
    if (!MatfxPluginIsAttached() && type == SKINPIPELINEMATFX) {
        type = SKINPIPELINEGENERIC;
    } else if (!ToonPluginIsAttached() && type == SKINPIPELINETOON) {
        type = SKINPIPELINEGENERIC;
    }
    return fn_80451E6C(atomic, type);
}

/* Puts an atomic whose geometry has a skin in the skin pipeline of a type (no caller uses the
 * result, so what an atomic without a skin gives is inferred) */
static inline RpAtomic *SkinAtomicSetup(RpAtomic *atomic, RwInt32 type) {
    RpGeometry *geometry = atomic->geometry;
    RpSkin *skin;
    RpAtomic *success = NULL;

    if (geometry != NULL) {
        skin = fn_8044CCAC(geometry);
        if (skin != NULL) {
            success = SkinAtomicAttachBestPipeForAttachedPlugins(atomic, type);
        }
    }
    return success;
}

/* Counts the most weights (up to four) that any vertex uses. The weights are compared with 0 as
 * integers. */
static inline void SkinFindMaxWeights(RpSkin *skin, RwMatrixWeights *matrixWeights,
                                      RwUInt32 numVertices) {
    RwUInt32 i;
    RwUInt32 j;

    skin->maxNumWeightsForVertex = 1;
    for (i = 0; i < numVertices; i++) {
        for (j = skin->maxNumWeightsForVertex; j < 4; j++) {
            if (((RwUInt32 *)&matrixWeights[i])[j] == 0) {
                break;
            }
            skin->maxNumWeightsForVertex++;
            if (skin->maxNumWeightsForVertex == 4) {
                return;
            }
        }
    }
}

/* Collects the bones that the vertices use */
static inline void SkinFindNumUsedBones(RpSkin *skin, RwUInt32 *indices, RwMatrixWeights *weights,
                                        RwUInt8 *usedBoneList, RwUInt32 *numUsedBones,
                                        RwUInt32 numVertices) {
    RwUInt32 i;
    RwUInt32 j;
    RwUInt32 k;

    *numUsedBones = 0;
    for (i = 0; i < numVertices; i++) {
        for (j = 0; j < skin->maxNumWeightsForVertex; j++) {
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
static inline RwBool SkinCreateSkinData(RpSkin *skin, RwUInt32 numBones, RwUInt32 numUsedBones,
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
    skin->numBones = numBones;
    skin->numBoneIds = numUsedBones;
    skin->boneIds = skin->unaligned;
    skin->skinToBoneMatrices = (RwMatrix *)(((RwUInt32)skin->boneIds + numUsedBones + 15) & ~15);
    skin->vertexBoneIndices = (RwUInt32 *)(skin->skinToBoneMatrices + numBones);
    skin->vertexBoneWeights = (RwMatrixWeights *)(skin->vertexBoneIndices + numVertices);

    /* (sic) When the caller of fn_8044BDF0 passes the number of used bones, nothing has filled its
     * list, and this copies uninitialised bytes into the skin. The original does that, too. */
    if (usedBoneList != NULL && numUsedBones != 0) {
        memcpy(skin->boneIds, usedBoneList, numUsedBones);
    }
    if (inverseMatrices != NULL) {
        RwUInt32 iBone = skin->numBones;

        while (iBone-- != 0) {
            skin->skinToBoneMatrices[iBone] = inverseMatrices[iBone];
        }
    }
    if (vertexIndices != NULL) {
        memcpy(skin->vertexBoneIndices, vertexIndices, numVertices * sizeof(RwUInt32));
    }
    if (vertexWeights != NULL) {
        memcpy(skin->vertexBoneWeights, vertexWeights, numVertices * sizeof(RwMatrixWeights));
    }
    return TRUE;
}

/* Creates a skin. Without numBonesUsed the bones that the vertices use are collected; without
 * maxWeights the most weights any vertex uses (up to four) is counted. */
static RpSkin *fn_8044BDF0(RwUInt32 numVertices, RwUInt32 numBones, RwUInt32 numBonesUsed,
                           RwUInt32 maxWeights, RwMatrixWeights *vertexWeights,
                           RwUInt32 *vertexIndices, RwMatrix *inverseMatrices) {
    RwUInt8 usedBoneList[256];
    RpSkin *skin;

    skin = RwFreeListAlloc(lbl_8056D708.freeList, rwMEMHINT_SKIN);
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
        RwFreeListFree(lbl_8056D708.freeList, skin);
        return NULL;
    }
    return skin;
}

/* Engine plugin constructor: on first use, opens the pipelines for the plugins present and creates
 * the skin free list and the matrix cache */
static void *fn_8044C174(void *instance, RwInt32 offsetInObject, RwInt32 sizeInObject) {
    RwUInt32 pipes;
    RwUInt32 size;

    if (lbl_8056D708.numInstances == 0) {
        pipes = SKINPIPELINEOPENGENERIC;
        if (MatfxPluginIsAttached()) {
            pipes |= SKINPIPELINEOPENMATFX;
        }
        if (ToonPluginIsAttached()) {
            pipes |= SKINPIPELINEOPENTOON;
        }
        fn_80451D60(pipes);

        lbl_8056D708.freeList = RwFreeListCreateAndPreallocateSpace(
            sizeof(RpSkin), lbl_805EDD80, 4, lbl_805EDD84, &lbl_805E1538,
            rwMEMHINTDUR_GLOBAL | rpID_SKINPLUGIN);
        size = 256 * sizeof(RwMatrix) + 15;
        lbl_8056D708.matrixCacheUnaligned = RwMalloc(size, rwMEMHINTDUR_GLOBAL | rpID_SKINPLUGIN);
        memset(lbl_8056D708.matrixCacheUnaligned, 0, size);
        lbl_8056D708.matrixCache =
            (RwMatrix *)(((RwUInt32)lbl_8056D708.matrixCacheUnaligned + 15) & ~15);
    }
    lbl_8056D708.numInstances++;
    return instance;
}

/* Engine plugin destructor: on last use, closes the pipelines and frees the free list and the
 * matrix cache */
static void *fn_8044C280(void *instance, RwInt32 offset, RwInt32 size) {
    if (--lbl_8056D708.numInstances == 0) {
        fn_80451E0C();
        RwFreeListDestroy(lbl_8056D708.freeList);
        lbl_8056D708.freeList = NULL;
        RwFree(lbl_8056D708.matrixCacheUnaligned);
        lbl_8056D708.matrixCacheUnaligned = NULL;
    }
    return instance;
}

/* Geometry plugin constructor */
static void *fn_8044C30C(void *object, RwInt32 offset, RwInt32 size) {
    RPSKINGEOMETRYGETDATA(object) = NULL;
    return object;
}

/* Geometry plugin destructor */
static void *fn_8044C324(void *object, RwInt32 offset, RwInt32 size) {
    RpGeometry *geometry = object;
    RpSkin *skin = RPSKINGEOMETRYGETDATA(geometry);

    if (skin != NULL) {
        fn_8044E758(geometry);
        RPSKINGEOMETRYGETDATA(geometry) = fn_8044CD4C(skin);
    }
    return object;
}

/* Geometry plugin copy: skins are not copied */
static void *fn_8044C38C(void *dstObject, const void *srcObject, RwInt32 offset, RwInt32 size) {
    return dstObject;
}

/* Atomic plugin constructor */
static void *fn_8044C390(void *object, RwInt32 offset, RwInt32 size) {
    RpAtomic *atomic = object;
    SkinAtomicData *atomicData = RPSKINATOMICGETDATA(atomic);

    memset(atomicData, 0, sizeof(SkinAtomicData));
    return object;
}

/* Atomic plugin destructor */
static void *fn_8044C3D8(void *object, RwInt32 offset, RwInt32 size) {
    RpAtomic *atomic = object;
    SkinAtomicData *atomicData = RPSKINATOMICGETDATA(atomic);

    if (atomicData->hierarchy != NULL) {
        atomicData->hierarchy = NULL;
    }
    return object;
}

/* Atomic plugin copy: shares the hierarchy */
static void *fn_8044C3FC(void *dstObject, const void *srcObject, RwInt32 offset, RwInt32 size) {
    const RpAtomic *srcAtomic = srcObject;
    const SkinAtomicData *srcAtomicData = RPSKINATOMICGETDATA(srcAtomic);
    RpAtomic *dstAtomic = dstObject;
    SkinAtomicData *dstAtomicData = RPSKINATOMICGETDATA(dstAtomic);

    dstAtomicData->hierarchy = srcAtomicData->hierarchy;
    return dstObject;
}

/* Puts a loaded skinned atomic in the skin pipeline that suits its other plugins */
static RwBool fn_8044C414(void *object, RwInt32 offset, RwInt32 size) {
    RwInt32 type = SKINPIPELINEGENERIC;
    RpAtomic *atomic = object;

    if (MatfxPluginIsAttached() &&
        *RWPLUGINOFFSET(RwUInt8, atomic, RpAtomicGetPluginOffset(rpID_MATFXPLUGIN)) != 0) {
        type = SKINPIPELINEMATFX;
    }
    SkinAtomicSetup(atomic, type);
    return TRUE;
}

/* Puts a loaded skinned atomic in the skin pipeline given by its rights */
static RwBool fn_8044C4D4(void *object, RwInt32 offset, RwInt32 size, RwUInt32 extraData) {
    RpAtomic *atomic = object;
    RwInt32 type = extraData;

    SkinAtomicSetup(atomic, type);
    return TRUE;
}

/* The size of a geometry's skin in the stream */
static RwInt32 fn_8044C56C(const void *object, RwInt32 offset, RwInt32 sizeInObject) {
    const RpGeometry *geometry = object;
    const RpSkin *skin = RPSKINGEOMETRYGETDATA(geometry);
    RwInt32 size = 0;

    if (skin != NULL) {
        if (!(geometry->flags & rpGEOMETRYNATIVE)) {
            RwUInt32 numVertices = geometry->numVertices;

            size = sizeof(RwUInt32);
            size += skin->numBoneIds;
            size += numVertices * sizeof(RwUInt32);
            size += numVertices * sizeof(RwMatrixWeights);
            size += skin->numBones * sizeof(RwMatrix);
            size += fn_8044BDBC(skin);
        } else {
            size = fn_8044E7D0(geometry);
        }
    }
    return size;
}

/* Writes a geometry's skin: the bone counts, the used bones, the vertex indices and weights, the
 * matrices and the split data */
static RwStream *fn_8044C5FC(RwStream *stream, RwInt32 length, const void *object, RwInt32 offset,
                             RwInt32 size) {
    const RpGeometry *geometry = object;
    const RpSkin *skin = RPSKINGEOMETRYGETDATA(geometry);
    RwUInt32 skinInfo;
    RwUInt32 numVertices;

    if (skin != NULL) {
        if (!(geometry->flags & rpGEOMETRYNATIVE)) {
            skinInfo = ((skin->maxNumWeightsForVertex & 0xFF) << 16) |
                       ((skin->numBoneIds & 0xFF) << 8) | (skin->numBones & 0xFF);
            numVertices = geometry->numVertices;
            if (RwStreamWriteInt32(stream, (RwInt32 *)&skinInfo, sizeof(RwUInt32)) == NULL) {
                return NULL;
            }
            if (RwStreamWrite(stream, skin->boneIds, skin->numBoneIds) == NULL) {
                return NULL;
            }
            if (RwStreamWriteInt32(stream, (RwInt32 *)skin->vertexBoneIndices,
                                   numVertices * sizeof(RwUInt32)) == NULL) {
                return NULL;
            }
            if (RwStreamWriteReal(stream, &skin->vertexBoneWeights->w0,
                                  numVertices * sizeof(RwMatrixWeights)) == NULL) {
                return NULL;
            }
            if (RwStreamWriteReal(stream, &skin->skinToBoneMatrices->right.x,
                                  skin->numBones * sizeof(RwMatrix)) == NULL) {
                return NULL;
            }
            if (fn_8044BB18(stream, skin) == NULL) {
                return NULL;
            }
        } else if (fn_8044E89C(stream, geometry) == NULL) {
            return NULL;
        }
    }
    return stream;
}

/* Reads a geometry's skin */
static RwStream *fn_8044C754(RwStream *stream, RwInt32 length, void *object, RwInt32 offset,
                             RwInt32 size) {
    RpGeometry *geometry = object;
    RwUInt32 skinInfo;
    RwUInt32 maxWeights;
    RwUInt32 numBones;
    RwUInt32 numUsedBones;
    RwUInt32 numVertices;
    RpSkin *skin;

    if (!(geometry->flags & rpGEOMETRYNATIVE)) {
        if (RwStreamReadInt32(stream, (RwInt32 *)&skinInfo, sizeof(RwUInt32)) == NULL) {
            return NULL;
        }
        numVertices = geometry->numVertices;
        numBones = skinInfo & 0xFF;
        numUsedBones = (skinInfo >> 8) & 0xFF;
        maxWeights = (skinInfo >> 16) & 0xFF;
        skin = fn_8044BDF0(numVertices, numBones, numUsedBones, maxWeights, NULL, NULL, NULL);
        if (skin == NULL) {
            return NULL;
        }
        if (numUsedBones != RwStreamRead(stream, skin->boneIds, numUsedBones)) {
            return NULL;
        }
        if (RwStreamReadInt32(stream, (RwInt32 *)skin->vertexBoneIndices,
                              numVertices * sizeof(RwUInt32)) == NULL) {
            return NULL;
        }
        if (RwStreamReadReal(stream, &skin->vertexBoneWeights->w0,
                             numVertices * sizeof(RwMatrixWeights)) == NULL) {
            return NULL;
        }
        skin->maxNumWeightsForVertex = maxWeights;
        if (RwStreamReadReal(stream, &skin->skinToBoneMatrices->right.x,
                             skin->numBones * sizeof(RwMatrix)) == NULL) {
            return NULL;
        }
        if (fn_8044BBFC(stream, skin) == NULL) {
            return NULL;
        }
        fn_8044CCC0(geometry, skin);
    } else if (fn_8044EAD0(stream, geometry) == NULL) {
        return NULL;
    }
    return stream;
}

/* Reads an atomic's skin chunk. Old files stored the skin with the atomic: it is read into the
 * geometry when that has no skin yet, otherwise the chunk is skipped. */
static RwStream *fn_8044C8C0(RwStream *stream, RwInt32 length, void *object, RwInt32 offset,
                             RwInt32 sizeInObject) {
    RpAtomic *atomic = object;
    RpGeometry *geometry = atomic->geometry;
    RpSkin *skin;
    RwUInt32 numBones;
    RwUInt32 numVertices;
    RwUInt32 iBone;

    skin = fn_8044CCAC(geometry);
    if (skin == NULL) {
        if (RwStreamReadInt32(stream, (RwInt32 *)&numBones, sizeof(RwUInt32)) == NULL) {
            return NULL;
        }
        numVertices = geometry->numVertices;
        skin = fn_8044BDF0(numVertices, numBones, numBones, 4, NULL, NULL, NULL);
        if (RwStreamSkip(stream, sizeof(RwUInt32)) == NULL) {
            return NULL;
        }
        if (RwStreamReadInt32(stream, (RwInt32 *)skin->vertexBoneIndices,
                              numVertices * sizeof(RwUInt32)) == NULL) {
            return NULL;
        }
        if (RwStreamReadReal(stream, &skin->vertexBoneWeights->w0,
                             numVertices * sizeof(RwMatrixWeights)) == NULL) {
            return NULL;
        }
        for (iBone = 0; iBone < skin->numBones; iBone++) {
            /* each matrix follows a bone's flags, index and parent */
            if (RwStreamSkip(stream, 12) == NULL) {
                return NULL;
            }
            if (RwStreamReadReal(stream, &skin->skinToBoneMatrices[iBone].right.x,
                                 sizeof(RwMatrix)) == NULL) {
                return NULL;
            }
        }

        SkinFindMaxWeights(skin, skin->vertexBoneWeights, numVertices);
        SkinFindNumUsedBones(skin, skin->vertexBoneIndices, skin->vertexBoneWeights, skin->boneIds,
                             &skin->numBoneIds, numVertices);
        fn_8044CCC0(geometry, skin);
    } else if (RwStreamSkip(stream, sizeInObject) == NULL) {
        return NULL;
    }
    return stream;
}

/* Writes an atomic's skin chunk: skins are written with their geometry */
static RwStream *fn_8044CB6C(RwStream *stream, RwInt32 length, const void *object, RwInt32 offset,
                             RwInt32 size) {
    return stream;
}

/* The size of an atomic's skin chunk */
static RwInt32 fn_8044CB70(const void *object, RwInt32 offset, RwInt32 size) {
    return fn_8044EE3C(object);
}

/* Attaches the plugin to the engine, atomics and geometries */
RwBool fn_8044CB90(void) {
    lbl_8056D708.engineOffset =
        RwEngineRegisterPlugin(0, rpID_SKINPLUGIN, fn_8044C174, fn_8044C280);
    lbl_8056D708.atomicOffset = RpAtomicRegisterPlugin(sizeof(SkinAtomicData), rpID_SKINPLUGIN,
                                                       fn_8044C390, fn_8044C3D8, fn_8044C3FC);
    RpAtomicRegisterPluginStream(rpID_SKINPLUGIN, fn_8044C8C0, fn_8044CB6C, fn_8044CB70);
    RpAtomicSetStreamAlwaysCallBack(rpID_SKINPLUGIN, fn_8044C414);
    RpAtomicSetStreamRightsCallBack(rpID_SKINPLUGIN, fn_8044C4D4);
    lbl_8056D708.geometryOffset = RpGeometryRegisterPlugin(sizeof(RpSkin *), rpID_SKINPLUGIN,
                                                           fn_8044C30C, fn_8044C324, fn_8044C38C);
    RpGeometryRegisterPluginStream(rpID_SKINPLUGIN, fn_8044C754, fn_8044C5FC, fn_8044C56C);
    return TRUE;
}

/* Sets the hierarchy that animates a skinned atomic */
RpAtomic *fn_8044CC98(RpAtomic *atomic, RpHAnimHierarchy *hierarchy) {
    SkinAtomicData *atomicData = RPSKINATOMICGETDATA(atomic);

    atomicData->hierarchy = hierarchy;
    return atomic;
}

/* The skin of a geometry */
RpSkin *fn_8044CCAC(RpGeometry *geometry) {
    return RPSKINGEOMETRYGETDATA(geometry);
}

/* Sets the skin of a geometry, releasing the previous one's instance data and instancing the new
 * one */
RpGeometry *fn_8044CCC0(RpGeometry *geometry, RpSkin *skin) {
    RpSkin *oldSkin = RPSKINGEOMETRYGETDATA(geometry);

    if (skin != oldSkin) {
        if (oldSkin != NULL) {
            fn_8044E758(geometry);
        }
        RPSKINGEOMETRYGETDATA(geometry) = skin;
        if (skin != NULL && fn_8044E6BC(geometry) == NULL) {
            return NULL;
        }
    }
    return geometry;
}

/* Destroys a skin */
RpSkin *fn_8044CD4C(RpSkin *skin) {
    if (skin->unaligned != NULL) {
        RwFree(skin->unaligned);
    }
    fn_8044BAB4(skin);
    RwFreeListFree(lbl_8056D708.freeList, skin);
    return NULL;
}

/* The bone indices of a skin's vertices */
RwUInt32 *fn_8044CDBC(RpSkin *skin) {
    return skin->vertexBoneIndices;
}
