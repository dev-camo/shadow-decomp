/* RenderWare skinning plugin (plugin ID 0x116), GameCube: the skin pipeline's instance, reinstance
 * and render callbacks, and preparing a geometry's skin for them. Skinned positions and normals are
 * instanced into vertex buffers that are double buffered against the GPU, the bone matrices are
 * updated from the hierarchy, and the skin is computed by the hand-written skinning kernels in
 * skinmatrixblend.c and skingcnasm.c. */
#include "rw/rpskin.h"
#include <dolphin/gx.h>
#include <dolphin/mtx.h>
#include <stdint.h>

SkinGlobals _rpSkinGlobals = {0};

/* Destroy callback of a skinned geometry's instance data, run before its resource entry is freed:
 * frees the separate entry the skinned vertices are computed into, restores the borrowed bind-pose
 * buffers to the vertex descriptors and clears the skin's or atomic's pointers to them */
static void _rpSkinMainResEntryCB(RwResEntry *resEntry) {
    RxGameCubeVertexBuffer *vbHeader = (RxGameCubeVertexBuffer *)(resEntry + 1);
    RpGeometry *geom;
    RwUInt32 flags;

    _rwDlTokenWaitDone(vbHeader->token);
    if (vbHeader->attr[0].array != NULL) {
        RwResourcesFreeResEntry(SKINVERTEXBUFFERENTRY(vbHeader->attr[0].array));
    }

    geom = resEntry->owner;
    /* the owner may be an atomic: then this reads its frame link (offset 8), not flags */
    flags = geom->flags;
    if (geom->object.type == rpATOMIC) {
        SkinAtomicData *atomicData = RPSKINATOMICGETDATA(geom);

        vbHeader->attr[0].array = atomicData->platformData.vertices;
        if (flags & rpGEOMETRYNORMALS) {
            vbHeader->attr[1].array = atomicData->platformData.normals;
        }
        atomicData->platformData.vertices = NULL;
        atomicData->platformData.normals = NULL;
    } else {
        RpSkin *skin = RPSKINGEOMETRYGETDATA(geom);

        vbHeader->attr[0].array = skin->platformData.vertices;
        if (flags & rpGEOMETRYNORMALS) {
            vbHeader->attr[1].array = skin->platformData.normals;
        }
        skin->platformData.vertices = NULL;
        skin->platformData.normals = NULL;
    }
}

/* Destroys an instanced vertex buffer once the GPU is done with it */
static void _rpSkinResEntryWaitDone(RwResEntry *resEntry) {
    _rwDlTokenWaitDone(((SkinVertexBuffer *)(resEntry + 1))->syncToken);
}

/* Prepares the vertex buffers that the skin is computed into: the bind-pose buffers move to the
 * owner the first time, a buffer the GPU is still reading is replaced, and a new buffer is
 * allocated as a resource entry when there is none */
RwBool _rpSkinVertexBuffersUpdate(RpSkin *skin, RpAtomic *atomic, RxGameCubeVertexBuffer *vbHeader,
                                  RxGameCubePipeData *pipeData) {
    RwResEntry *childResEntry;
    RwResEntry *parentResEntry;
    RpGeometry *geometry = atomic->geometry;

    RwResourcesUseResEntry(pipeData->resEntry);
    pipeData->resEntry->destroyNotify = _rpSkinMainResEntryCB;

    if (((RwObject *)pipeData->resEntry->owner)->type == rpATOMIC) {
        SkinAtomicData *atomicData = RPSKINATOMICGETDATA(pipeData->resEntry->owner);

        if (atomicData->platformData.vertices == NULL) {
            atomicData->platformData.vertices = vbHeader->attr[0].array;
            vbHeader->attr[0].array = NULL;
            if (geometry->flags & rpGEOMETRYNORMALS) {
                atomicData->platformData.normals = vbHeader->attr[1].array;
                vbHeader->attr[1].array = NULL;
            }
        }
    } else if (skin->platformData.vertices == NULL) {
        skin->platformData.vertices = vbHeader->attr[0].array;
        vbHeader->attr[0].array = NULL;
        if (geometry->flags & rpGEOMETRYNORMALS) {
            skin->platformData.normals = vbHeader->attr[1].array;
            vbHeader->attr[1].array = NULL;
        }
    }

    /* a buffer the GPU may still read is left to its entry */
    if (vbHeader->attr[0].array != NULL) {
        RwUInt16 token = SKINVERTEXBUFFER(vbHeader->attr[0].array)->syncToken;

        if (!_rwDlTokenQueryDone(token)) {
            SKINVERTEXBUFFERENTRY(vbHeader->attr[0].array)->ownerRef = NULL;
            vbHeader->attr[0].array = NULL;
            if (geometry->flags & rpGEOMETRYNORMALS) {
                vbHeader->attr[1].array = NULL;
            }
        }
    }

    if (vbHeader->attr[0].array == NULL) {
        RwUInt32 size;
        RpGameCubeVtxFmt *vtxFmt = GAMECUBEVERTEXFORMAT(geometry);

        /* the buffer header, then 32-byte aligned positions and normals */
        if (vtxFmt != NULL) {
            /* the bytes of an xyz vector of each GX component type (u8, s8, u16, s16, f32) */
            RwUInt32 vtxSizeConvTable[5] = {3, 3, 6, 6, 12};

            size = ((geometry->numVertices * vtxSizeConvTable[vtxFmt->pos] + 31) & ~31) + 6;
            if (geometry->flags & rpGEOMETRYNORMALS) {
                /* binormals and tangents, when present, follow each normal */
                size += (geometry->numVertices *
                             (vtxSizeConvTable[vtxFmt->norm] * (vtxFmt->nbt != 0 ? 3 : 1)) +
                         31) &
                        ~31;
            }
        } else {
            size = ((geometry->numVertices * sizeof(RwV3d) + 31) & ~31) + 6;
            if (geometry->flags & rpGEOMETRYNORMALS) {
                size += (geometry->numVertices * sizeof(RwV3d) + 31) & ~31;
            }
        }

        childResEntry = RwResourcesAllocateResEntry(atomic, (RwResEntry **)&vbHeader->attr[0].array,
                                                    size, _rpSkinResEntryWaitDone);
        if (geometry->numMorphTargets == 1) {
            parentResEntry = geometry->repEntry;
        } else {
            parentResEntry = atomic->repEntry;
        }
        if (childResEntry == NULL || parentResEntry == NULL) {
            if (childResEntry != NULL) {
                RwResourcesFreeResEntry(childResEntry);
            }
            return FALSE;
        }

        vbHeader->attr[0].array =
            (void *)(((uintptr_t)vbHeader->attr[0].array + sizeof(RwResEntry) + 6 + 31) &
                     ~(uintptr_t)31);
        if (geometry->flags & rpGEOMETRYNORMALS) {
            vbHeader->attr[1].array =
                (RwUInt8 *)vbHeader->attr[0].array +
                ((geometry->numVertices * vbHeader->attr[0].stride + 31) & ~31);
        }
        SKINVERTEXBUFFERENTRY(vbHeader->attr[0].array) = childResEntry;
    } else {
        RwResourcesUseResEntry(SKINVERTEXBUFFERENTRY(vbHeader->attr[0].array));
    }

    SKINVERTEXBUFFER(vbHeader->attr[0].array)->syncToken = _rwDlTokenGetCurrent();
    return TRUE;
}

/* Updates the skin's bone matrices from the hierarchy: the bone's frame or the hierarchy's matrix,
 * after the skin-to-bone matrix, and for skins drawn with the atomic's frame, before the inverse of
 * that frame */
void _rpSkinMatrixBlendUpdate(RwMatrix *matDst, const RpSkin *skin, const RwMatrix *ltm,
                              RpHAnimHierarchy *hierarchy) {
    if (hierarchy == NULL) {
        return;
    }

    if (hierarchy->flags & rpHANIMHIERARCHYNOMATRICES) {
        RwUInt32 i;
        RwMatrix *lastMatrix;
        RwMatrix inverseLTM;

        if (skin->vertexMaps.maxWeights > 1 || skin->platformData.skinType == rpSKINTYPETOON) {
            inverseLTM.flags = 0;
            RwMatrixInvert(&inverseLTM, ltm);
            lastMatrix = &inverseLTM;
        } else {
            lastMatrix = &_RwDlInvCamLTM;
        }

        for (i = 0; i < skin->boneData.numUsedBones; i++) {
            RwMatrix tmpMatrix;
            RwMatrix *hierLTM;

            tmpMatrix.flags = 0;
            hierLTM = RwFrameGetLTM(hierarchy->pNodeInfo[skin->boneData.usedBoneList[i]].pFrame);
            RwMatrixMultiply(&tmpMatrix,
                             &skin->boneData.invBoneToSkinMat[skin->boneData.usedBoneList[i]],
                             hierLTM);
            RwMatrixMultiply(&matDst[skin->boneData.usedBoneList[i]], &tmpMatrix, lastMatrix);
        }
    } else if (hierarchy->flags & rpHANIMHIERARCHYLOCALSPACEMATRICES) {
        if (skin->vertexMaps.maxWeights > 1 || skin->platformData.skinType == rpSKINTYPETOON) {
            RwUInt32 i;

            for (i = 0; i < skin->boneData.numUsedBones; i++) {
                RwMatrixMultiply(&matDst[skin->boneData.usedBoneList[i]],
                                 &skin->boneData.invBoneToSkinMat[skin->boneData.usedBoneList[i]],
                                 &hierarchy->pMatrixArray[skin->boneData.usedBoneList[i]]);
            }
        } else {
            RwMatrix transMatrix;

            transMatrix.flags = 0;
            RwMatrixMultiply(&transMatrix, ltm, &_RwDlInvCamLTM);
            _rpSkinMatrixBlendUpdateASM(matDst, skin->boneData.invBoneToSkinMat,
                                        hierarchy->pMatrixArray, &transMatrix,
                                        skin->boneData.usedBoneList, skin->boneData.numUsedBones);
        }
    } else {
        RwMatrix *lastMatrix;
        RwMatrix inverseLTM;

        if (skin->vertexMaps.maxWeights > 1 || skin->platformData.skinType == rpSKINTYPETOON) {
            inverseLTM.flags = 0;
            RwMatrixInvert(&inverseLTM, ltm);
            lastMatrix = &inverseLTM;
        } else {
            lastMatrix = &_RwDlInvCamLTM;
        }
        _rpSkinMatrixBlendUpdateASM(matDst, skin->boneData.invBoneToSkinMat,
                                    hierarchy->pMatrixArray, lastMatrix,
                                    skin->boneData.usedBoneList, skin->boneData.numUsedBones);
    }
}

/* Skins the positions of a geometry into dstVertices */
void _rpSkinBlendBodyP(RpSkin *skin, RwMatrix *matrixCache, void *srcVertices, void *dstVertices,
                       RpGameCubeVtxFmt *vtxFmt, RwInt32 numVertices) {
    RwUInt32 gqr5value; /* GQR5 is restored after the kernels */
    register RwUInt32 *gqr5address = &gqr5value;
    /* GQR5 passes through this register to and from gqr5value */
    register RwUInt32 tmp;
    /* GQR5 loads the byte weights as unsigned bytes scaled by 2^-7 */
    register RwUInt32 weightGQR = 0x07040000;
    register RwUInt32 posGQR = 0;
    RwUInt32 size;
    SkinAsmData asmData;

    asmData.dstVertices = dstVertices;
    asmData.srcVertices = srcVertices;
    asmData.numVerts = numVertices;
    if (vtxFmt != NULL) {
        RwUInt8 vtxFmtTypeConvTable[5] = {4, 6, 5, 7, 0};
        RwUInt8 vtxFmtSizeConvTable[5] = {1, 1, 2, 2, 4};

        posGQR = (vtxFmt->posFrac << 8) | vtxFmtTypeConvTable[vtxFmt->pos];
        posGQR |= posGQR << 16;
        asmData.posSize = vtxFmtSizeConvTable[vtxFmt->pos];
    } else {
        asmData.posSize = 4;
    }

    // clang-format off
    asm {
        mfspr tmp, GQR5
        stw tmp, 0(gqr5address)
        mtspr GQR5, weightGQR
        mtspr GQR6, posGQR
    }
    // clang-format on

    switch (skin->vertexMaps.maxWeights) {
    case 1: {
        RwInt32 i;

        for (i = 0; i < numVertices; i++) {
            RwInt32 index = skin->vertexMaps.matrixIndices[i] & 0xFF;

            /* (sic) transforms the skin's bind-pose positions rather than srcVertices, as the
             * original does */
            RwV3dTransformPoint((RwV3d *)dstVertices + i, (RwV3d *)skin->platformData.vertices + i,
                                &matrixCache[index]);
        }
        break;
    }
    case 2:
        _rwDlSkinUpdate2WeightsP(matrixCache, skin, &asmData);
        break;
    case 3:
        _rwDlSkinUpdate3WeightsP(matrixCache, skin, &asmData);
        break;
    case 4:
        _rwDlSkinUpdate4WeightsP(matrixCache, skin, &asmData);
        break;
    }

    // clang-format off
    asm {
        lwz tmp, 0(gqr5address)
        mtspr GQR5, tmp
    }
    // clang-format on

    size = (numVertices * (asmData.posSize * 3) + 31) & ~31;
    DCFlushRange(dstVertices, size);
    GXInvalidateVtxCache();
}

/* Skins the positions and normals of a geometry */
void _rpSkinBlendBodyPN(RpSkin *skin, RwMatrix *matrixCache, void *srcVertices, void *srcNormals,
                        void *dstVertices, void *dstNormals, RpGameCubeVtxFmt *vtxFmt,
                        RwInt32 numVertices) {
    RwUInt32 gqr5value; /* GQR5 is restored after the kernels */
    register RwUInt32 *gqr5address = &gqr5value;
    /* GQR5 passes through this register to and from gqr5value */
    register RwUInt32 tmp;
    /* GQR5 loads the byte weights as unsigned bytes scaled by 2^-7 */
    register RwUInt32 weightGQR = 0x07040000;
    register RwUInt32 posGQR = 0;
    register RwUInt32 normGQR = 0;
    RwUInt32 size;
    SkinAsmData asmData;

    asmData.dstVertices = dstVertices;
    asmData.dstNormals = dstNormals;
    asmData.srcVertices = srcVertices;
    asmData.srcNormals = srcNormals;
    asmData.numVerts = numVertices;
    if (vtxFmt != NULL) {
        RwUInt8 vtxFmtTypeConvTable[5] = {4, 6, 5, 7, 0};
        RwUInt8 vtxFmtSizeConvTable[5] = {1, 1, 2, 2, 4};
        RwUInt8 vtxFmtNormConvTable[5] = {0, 6, 0, 14, 0};

        posGQR = (vtxFmt->posFrac << 8) | vtxFmtTypeConvTable[vtxFmt->pos];
        posGQR |= posGQR << 16;
        asmData.posSize = vtxFmtSizeConvTable[vtxFmt->pos];
        normGQR = (vtxFmtNormConvTable[vtxFmt->norm] << 8) | vtxFmtTypeConvTable[vtxFmt->norm];
        normGQR |= normGQR << 16;
        asmData.nrmSize = vtxFmtSizeConvTable[vtxFmt->norm];
        asmData.nrmSkip = vtxFmt->nbt != 0 ? asmData.nrmSize * 6 : 0;
    } else {
        asmData.posSize = 4;
        asmData.nrmSize = 4;
        asmData.nrmSkip = 0;
    }

    // clang-format off
    asm {
        mfspr tmp, GQR5
        stw tmp, 0(gqr5address)
        mtspr GQR5, weightGQR
        mtspr GQR6, posGQR
        mtspr GQR7, normGQR
    }
    // clang-format on

    switch (skin->vertexMaps.maxWeights) {
    case 1: {
        RwInt32 i;

        for (i = 0; i < numVertices; i++) {
            RwInt32 index = skin->vertexMaps.matrixIndices[i] & 0xFF;

            RwV3dTransformPoint((RwV3d *)dstVertices + i, (RwV3d *)srcVertices + i,
                                &matrixCache[index]);
            RwV3dTransformVector((RwV3d *)dstNormals + i, (RwV3d *)srcNormals + i,
                                 &matrixCache[index]);
        }
        break;
    }
    case 2:
        _rwDlSkinUpdate2WeightsPN(matrixCache, skin, &asmData);
        break;
    case 3:
        _rwDlSkinUpdate3WeightsPN(matrixCache, skin, &asmData);
        break;
    case 4:
        _rwDlSkinUpdate4WeightsPN(matrixCache, skin, &asmData);
        break;
    }

    // clang-format off
    asm {
        lwz tmp, 0(gqr5address)
        mtspr GQR5, tmp
    }
    // clang-format on

    size = (numVertices * (asmData.posSize * 3) + 31) & ~31;
    size += numVertices * (asmData.nrmSkip + asmData.nrmSize * 3);
    DCFlushRange(dstVertices, size);
    GXInvalidateVtxCache();
}

/* Instances a skinned geometry: rigid skins and toon skins drawn with the frame use the skin
 * instancing, others the generic instancing; geometries with native data use the native skin
 * instancing in render mode 1 */
void *_rpSkinInstanceCallback(void *object, RxGameCubePipeData *pipeData) {
    void *owner;
    RpAtomic *atomic = object;
    RpGeometry *geometry = atomic->geometry;
    RwResEntry **resEntryOwner;
    RpSkin *skin = RpSkinGeometryGetSkin(geometry);

    if (geometry->numMorphTargets != 1) {
        owner = atomic;
        resEntryOwner = &atomic->repEntry;
    } else {
        owner = geometry;
        resEntryOwner = &geometry->repEntry;
    }

    if (skin->vertexMaps.maxWeights > 1 || skin->platformData.skinType == rpSKINTYPETOON) {
        if (geometry->flags & rpGEOMETRYNATIVEINSTANCE) {
            if (_RwDlPreInstanceOptimize == 1) {
                pipeData->resEntry =
                    _rwDlGeometrySkinInstanceOptimized(geometry, owner, resEntryOwner);
            } else {
                pipeData->resEntry = _rwDlGeometryInstanceFast(geometry, owner, resEntryOwner);
            }
        } else {
            pipeData->resEntry = _rwDlGeometryInstanceFast(geometry, owner, resEntryOwner);
        }
    } else if (geometry->flags & rpGEOMETRYNATIVEINSTANCE) {
        if (_RwDlPreInstanceOptimize == 1) {
            pipeData->resEntry = _rwDlGeometrySkinInstanceOptimized(geometry, owner, resEntryOwner);
        } else {
            pipeData->resEntry = _rwDlGeometrySkinInstanceFast(geometry, owner, resEntryOwner);
        }
    } else {
        pipeData->resEntry = _rwDlGeometrySkinInstanceFast(geometry, owner, resEntryOwner);
    }
    geometry->lockedSinceLastInst = 0;
    return atomic;
}

/* Reinstances a skinned geometry: updates the bone matrices and skins the vertices into a fresh
 * vertex buffer */
void *_rpSkinAtomicReinstanceCallBack(void *object, RxGameCubePipeData *pipeData) {
    RxGameCubeVertexBuffer *vbHeader;
    RpAtomic *atomic = object;
    RpGeometry *geometry = atomic->geometry;
    RpSkin *skin = RPSKINGEOMETRYGETDATA(geometry);

    if (skin->vertexMaps.maxWeights > 1 || skin->platformData.skinType == rpSKINTYPETOON) {
        void **positions;
        void **normals;

        vbHeader = (RxGameCubeVertexBuffer *)(pipeData->resEntry + 1);
        if (((RwObject *)pipeData->resEntry->owner)->type == rpATOMIC) {
            SkinAtomicData *atomicData = RPSKINATOMICGETDATA(pipeData->resEntry->owner);

            positions = &atomicData->platformData.vertices;
            normals = &atomicData->platformData.normals;
        } else {
            positions = &skin->platformData.vertices;
            normals = &skin->platformData.normals;
        }

        if (*positions == NULL) {
            if (!(geometry->flags & rpGEOMETRYNATIVE)) {
                _rxGCAtomicDefaultReinstanceCallback(atomic, pipeData);
            }
            *positions = vbHeader->attr[0].array;
            vbHeader->attr[0].array = NULL;
            if (geometry->flags & rpGEOMETRYNORMALS) {
                *normals = vbHeader->attr[1].array;
                vbHeader->attr[1].array = NULL;
            }
        } else if (!(geometry->flags & rpGEOMETRYNATIVE)) {
            /* refresh the bind pose from the geometry */
            void *tmpPositions = vbHeader->attr[0].array;

            vbHeader->attr[0].array = *positions;
            if (geometry->flags & rpGEOMETRYNORMALS) {
                void *tmpNormals = vbHeader->attr[1].array;

                vbHeader->attr[1].array = *normals;
                _rxGCAtomicDefaultReinstanceCallback(atomic, pipeData);
                vbHeader->attr[1].array = tmpNormals;
            } else {
                _rxGCAtomicDefaultReinstanceCallback(atomic, pipeData);
            }
            vbHeader->attr[0].array = tmpPositions;
        }

        if (!_rpSkinVertexBuffersUpdate(skin, atomic, vbHeader, pipeData)) {
            return NULL;
        }
        _rpSkinMatrixBlendUpdate(_rpSkinGlobals.matrixCache.aligned, skin,
                                 RwFrameGetLTM(atomic->object.object.parent),
                                 RPSKINATOMICGETDATA(atomic)->hierarchy);
        if (geometry->flags & rpGEOMETRYNORMALS) {
            _rpSkinBlendBodyPN(skin, _rpSkinGlobals.matrixCache.aligned, *positions, *normals,
                               vbHeader->attr[0].array, vbHeader->attr[1].array,
                               GAMECUBEVERTEXFORMAT(geometry), geometry->numVertices);
        } else {
            _rpSkinBlendBodyP(skin, _rpSkinGlobals.matrixCache.aligned, *positions,
                              vbHeader->attr[0].array, GAMECUBEVERTEXFORMAT(geometry),
                              geometry->numVertices);
        }
    } else {
        _rpSkinMatrixBlendUpdate(_rpSkinGlobals.matrixCache.aligned, skin,
                                 RwFrameGetLTM(atomic->object.object.parent),
                                 RPSKINATOMICGETDATA(atomic)->hierarchy);
    }
    return object;
}

/* Loads a bone matrix into a GX position (and normal) matrix slot: RenderWare matrices are column
 * vectors with the x and z axes the other way round */
void _rpSkinLoadMatrix(RwMatrix *matrix, RwUInt32 index, RwBool normals) {
    Mtx mtx;

    mtx[0][0] = -matrix->right.x;
    mtx[0][1] = -matrix->up.x;
    mtx[0][2] = -matrix->at.x;
    mtx[0][3] = -matrix->pos.x;
    mtx[1][0] = matrix->right.y;
    mtx[1][1] = matrix->up.y;
    mtx[1][2] = matrix->at.y;
    mtx[1][3] = matrix->pos.y;
    mtx[2][0] = -matrix->right.z;
    mtx[2][1] = -matrix->up.z;
    mtx[2][2] = -matrix->at.z;
    mtx[2][3] = -matrix->pos.z;
    GXLoadPosMtxImm(mtx, index);
    if (normals) {
        GXLoadNrmMtxImm(mtx, index);
    }
}

/* Loads the bone matrices that a split mesh uses into consecutive GX matrix slots */
void _rpSkinLoadMatrixPalette(RpSkin *skin, RwUInt32 mesh, RwBool normals) {
    RwUInt8 i;
    RwUInt8 index;
    RwUInt8 count;
    RwUInt32 matrixID;

    index = skin->skinSplitData.meshRLECount[mesh * 2] * 2;
    count = skin->skinSplitData.meshRLECount[mesh * 2 + 1];
    matrixID = 0;
    for (i = 0; i < count; i++) {
        RwUInt32 j;
        RwUInt8 start = skin->skinSplitData.meshRLE[index + i * 2];
        RwUInt8 run = skin->skinSplitData.meshRLE[index + i * 2 + 1];

        for (j = 0; j < run; j++) {
            _rpSkinLoadMatrix(&_rpSkinGlobals.matrixCache.aligned[start + j], matrixID, normals);
            matrixID += 3;
        }
    }
}

/* Renders a skinned atomic: rigid skins load their bone matrices up front, or per mesh when split;
 * each mesh sets its texture and material color and calls its display list */
void *_rpSkinRenderCallback(void *object, RxGameCubePipeData *pipeData) {
    RwUInt32 numMeshes;
    RxGameCubeVertexBuffer *vbHeader = (RxGameCubeVertexBuffer *)(pipeData->resEntry + 1);
    RxGameCubeDisplayList *dList;
    RpSkin *skin;
    RpMesh *mesh;
    RwMatrix *ltm;
    RpGameCubeVtxFmt *fmt;
    RpGameCubeMaterialColorCallBack matFunc;
    RwUInt32 i;

    dList = RPGAMECUBEINSTANCEDISPLAYLISTS(vbHeader);
    vbHeader->token = _rwDlTokenGetCurrent();
    ltm = RwFrameGetLTM(((RpAtomic *)object)->object.object.parent);
    _rwDlVtxFmtSetup(GAMECUBEVERTEXFORMAT(((RpAtomic *)object)->geometry), pipeData);

    skin = RpSkinGeometryGetSkin(((RpAtomic *)object)->geometry);
    if (skin->vertexMaps.maxWeights > 1 || skin->platformData.skinType == rpSKINTYPETOON) {
        _rwDlTransformSetup(ltm, (pipeData->flags & rpGEOMETRYNORMALS) ? TRUE : FALSE);
    } else {
        GXSetVtxDesc(GX_VA_PNMTXIDX, GX_DIRECT);
    }
    /* the format is looked up here, but not used */
    fmt = GAMECUBEVERTEXFORMAT(((RpAtomic *)object)->geometry);
    if (fmt == NULL) {
        fmt = _rpGameCubeVtxFmtGetDefault();
    }

    matFunc = _rwDlObjectRenderSetup(pipeData->flags, pipeData->lightMask, pipeData->ambientLight,
                                     vbHeader->flags & rpGAMECUBEINSTANCEPRELITALPHA);
    numMeshes = pipeData->meshHeader->numMeshes;
    mesh = (RpMesh *)(pipeData->meshHeader + 1);

    /* rigid skins load all their bone matrices up front */
    if (skin->vertexMaps.maxWeights == 1 && skin->skinSplitData.numMeshes == 0) {
        for (i = 0; i < skin->boneData.numUsedBones; i++) {
            _rpSkinLoadMatrix(&_rpSkinGlobals.matrixCache.aligned[skin->boneData.usedBoneList[i]],
                              i * 3, (pipeData->flags & rpGEOMETRYNORMALS) ? TRUE : FALSE);
        }
    }

    if (pipeData->flags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) {
        while (numMeshes-- != 0) {
            RwTexture *texture = mesh->material->texture;

            _rwDlTextureSet(texture, 0);
            if (texture != NULL && texture->raster != NULL) {
                RwGameCubeRasterExtension *rasExt = RWPLUGINOFFSET(
                    RwGameCubeRasterExtension, texture->raster->parent, _RwGameCubeRasterExtOffset);

                _rwDlRenderStateSetZCompLoc((rasExt->flags & 1) ^ 1);
            } else {
                _rwDlRenderStateSetZCompLoc(TRUE);
            }
            if (matFunc != NULL) {
                matFunc(&pipeData->ambientLightColor, &mesh->material->color,
                        mesh->material->surfaceProps.ambient);
            }
            if (skin->vertexMaps.maxWeights == 1 && skin->skinSplitData.numMeshes != 0) {
                _rpSkinLoadMatrixPalette(skin, pipeData->meshHeader->numMeshes - (numMeshes + 1),
                                         (pipeData->flags & rpGEOMETRYNORMALS) ? TRUE : FALSE);
            }
            GXCallDisplayList(dList->displayList, dList->size);
            dList++;
            mesh++;
        }
    } else {
        _rwDlRenderStateSetZCompLoc(TRUE);
        while (numMeshes-- != 0) {
            if (matFunc != NULL) {
                matFunc(&pipeData->ambientLightColor, &mesh->material->color,
                        mesh->material->surfaceProps.ambient);
            }
            if (skin->vertexMaps.maxWeights == 1 && skin->skinSplitData.numMeshes != 0) {
                _rpSkinLoadMatrixPalette(skin, pipeData->meshHeader->numMeshes - (numMeshes + 1),
                                         (pipeData->flags & rpGEOMETRYNORMALS) ? TRUE : FALSE);
            }
            GXCallDisplayList(dList->displayList, dList->size);
            dList++;
            mesh++;
        }
    }
    return object;
}

/* A vertex's four weights as an array: RwMatrixWeights keeps the library's four named members, which
 * are consecutive RwReals with no padding (its size check is 0x10), and the original indexes them
 * from the first one at a 0x10-byte vertex stride. */
#define SKINVERTEXWEIGHTS(skin, vertex) (&(skin)->vertexMaps.matrixWeights[vertex].w0)

/* Prepares a skin's weights for the kernels: each vertex's weights are sorted heaviest first with
 * their bone indices, and for skins with more than one weight per vertex they are stored as bytes
 * (1.0 is 128) that add up to at least 128, with the bone indices as bytes in the same order */
static RpSkin *_rpSkinCreate(RpSkin *skin, RwUInt32 numVertices) {
    RwUInt32 i;

    skin->platformData.vertices = NULL;
    skin->platformData.normals = NULL;
    skin->platformData.weights = NULL;
    skin->platformData.indices = NULL;

    for (i = 0; i < numVertices; i++) {
        RwUInt32 j;
        RwUInt32 k;

        for (j = 0; j < 3; j++) {
            /* compare the j-th weight with each later one */
            for (k = 1; k < 4 - j; k++) {
                if (*(SKINVERTEXWEIGHTS(skin, i) + j + k) > SKINVERTEXWEIGHTS(skin, i)[j]) {
                    RwReal tmp = SKINVERTEXWEIGHTS(skin, i)[j];
                    RwUInt32 index1;
                    RwUInt32 index2;

                    SKINVERTEXWEIGHTS(skin, i)[j] = *(SKINVERTEXWEIGHTS(skin, i) + j + k);
                    *(SKINVERTEXWEIGHTS(skin, i) + j + k) = tmp;

                    /* The masks shift a plain int constant. For a shift of 24 the byte reaches the
                     * sign bit; this compiler computes the intended 32-bit mask. */
                    index1 = (skin->vertexMaps.matrixIndices[i] >> (j * 8)) & 0xFF;
                    index2 = (skin->vertexMaps.matrixIndices[i] >> ((j + k) * 8)) & 0xFF;
                    skin->vertexMaps.matrixIndices[i] &= ~(0xFF << (j * 8));
                    skin->vertexMaps.matrixIndices[i] |= index2 << (j * 8);
                    skin->vertexMaps.matrixIndices[i] &= ~(0xFF << ((j + k) * 8));
                    skin->vertexMaps.matrixIndices[i] |= index1 << ((j + k) * 8);
                }
            }
        }
    }

    if (skin->vertexMaps.maxWeights > 1) {
        RwUInt32 i;
        RwUInt32 size;
        RwUInt8 *weight;
        RwUInt8 *indices;

        size = numVertices * (skin->vertexMaps.maxWeights * 2) + 3;
        skin->platformData.weights = RwMalloc(size, rwMEMHINTDUR_EVENT | rpID_SKINPLUGIN);
        weight = skin->platformData.weights;
        for (i = 0; i < numVertices; i++) {
            RwUInt32 j;
            RwUInt8 sum = 0;

            for (j = 0; j < skin->vertexMaps.maxWeights; j++) {
                *weight = 128.0f * SKINVERTEXWEIGHTS(skin, i)[j];
                sum += *weight++;
            }
            /* make up the rounding on the heaviest weights */
            if (sum < 128) {
                for (j = 0; j < skin->vertexMaps.maxWeights; j++) {
                    /* the vertex's j-th weight */
                    (*(weight - (skin->vertexMaps.maxWeights - j)))++;
                    sum++;
                    if (sum == 128) {
                        break;
                    }
                }
            }
        }

        skin->platformData.indices =
            skin->platformData.weights + skin->vertexMaps.maxWeights * numVertices;
        skin->platformData.indices =
            (RwUInt8 *)(((uintptr_t)skin->platformData.indices + 3) & ~(uintptr_t)3);
        indices = skin->platformData.indices;
        for (i = 0; i < numVertices; i++) {
            RwUInt32 j;

            for (j = 0; j < skin->vertexMaps.maxWeights; j++) {
                *indices++ = skin->vertexMaps.matrixIndices[i] >> (j * 8);
            }
        }
    }
    return skin;
}

/* Prepares a geometry's skin for instancing: native geometries have their vertices and normals
 * marked for reinstancing, others get the byte weights the kernels read */
RpGeometry *_rpSkinInitialize(RpGeometry *geometry) {
    RpSkin *skin = RPSKINGEOMETRYGETDATA(geometry);

    if (skin != NULL) {
        if (geometry->flags & rpGEOMETRYNATIVE) {
            if (geometry->flags & rpGEOMETRYNORMALS) {
                geometry->lockedSinceLastInst |= rpGEOMETRYLOCKVERTICES | rpGEOMETRYLOCKNORMALS;
            } else {
                geometry->lockedSinceLastInst |= rpGEOMETRYLOCKVERTICES;
            }
            skin->platformData.vertices = NULL;
            skin->platformData.normals = NULL;
        } else if (_rpSkinCreate(skin, geometry->numVertices) == NULL) {
            return NULL;
        }
    }
    return geometry;
}

/* Releases a geometry's skin data for the kernels */
RpGeometry *_rpSkinDeinitialize(RpGeometry *geometry) {
    RpSkin *skin = RPSKINGEOMETRYGETDATA(geometry);

    if (skin->platformData.weights != NULL) {
        RwFree(skin->platformData.weights);
        skin->platformData.weights = NULL;
        skin->platformData.indices = NULL;
    }
    skin->platformData.vertices = NULL;
    skin->platformData.normals = NULL;
    return geometry;
}
