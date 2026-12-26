/* RenderWare particle tank plugin (plugin ID 0x12F): the atomic plugin data, tank creation with
 * its stream layouts, the tank's render callback, and stream locking. */
#include "rw/rpptank.h"
#include <stdint.h>
#include <string.h>

#define rwMEMHINT_PTANK (rwMEMHINTDUR_EVENT | rpID_PTANKPLUGIN)

RwInt32 _rpPTankGlobalsOffset;    /* engine plugin offset */
RwInt32 _rpPTankAtomicDataOffset; /* atomic plugin offset */

/* The size of each stream element, in the order of the streams in RpPTankData */
const RwInt32 datasize[PTANKNUMCLUSTERS] = {
    sizeof(RwV3d),  sizeof(RwMatrix),        sizeof(RwV3d),
    sizeof(RwV2d),  sizeof(RwRGBA),          4 * sizeof(RwRGBA),
    sizeof(RwReal), 2 * sizeof(RwTexCoords), 4 * sizeof(RwTexCoords),
};

/* Atomic plugin constructor */
static void *PTankAtomicInit(void *object, RwInt32 offset, RwInt32 size) {
    PTANKEXT(object) = NULL;
    return object;
}

/* Atomic plugin destructor */
static void *PTankAtomicDestruct(void *object, RwInt32 offset, RwInt32 size) {
    if (PTANKEXT(object) != NULL) {
        RpMaterialSetTexture(((RpAtomic *)object)->geometry->matList.materials[0], NULL);
        if (PTANKEXT(object)->rawdata != NULL) {
            RwFree(PTANKEXT(object)->rawdata);
        }
        RwFree(PTANKEXT(object));
        PTANKEXT(object) = NULL;
    }
    return object;
}

/* Attaches the plugin */
RwBool RpPTankPluginAttach(void) {
    _rpPTankGlobalsOffset =
        RwEngineRegisterPlugin(sizeof(void *), rpID_PTANKPLUGIN, PTankOpen, PTankClose);
    if (_rpPTankGlobalsOffset >= 0) {
        _rpPTankAtomicDataOffset =
            RpAtomicRegisterPlugin(sizeof(RpPTankAtomicExtPrv *), rpID_PTANKPLUGIN, PTankAtomicInit,
                                   PTankAtomicDestruct, NULL);
        return _rpPTankAtomicDataOffset >= 0;
    }
    return FALSE;
}

/* Allocates the streams of a tank as one array each */
static RwBool rpPTankAStructAlloc(RpPTankAtomicExtPrv *ptankGlobal, RwUInt32 dataFlags,
                                  RwUInt32 platFlags) {
    RwBool result = FALSE;
    RwInt32 gotPosition = (dataFlags & rpPTANKDFLAGPOSITION) != 0;
    RwInt32 gotColor = (dataFlags & rpPTANKDFLAGCOLOR) != 0;
    RwInt32 gotSize = (dataFlags & rpPTANKDFLAGSIZE) != 0;
    RwInt32 gotMatrix = (dataFlags & rpPTANKDFLAGMATRIX) != 0;
    RwInt32 gotNormal = (dataFlags & rpPTANKDFLAGNORMAL) != 0;
    RwInt32 got2DRotate = (dataFlags & rpPTANKDFLAG2DROTATE) != 0;
    RwInt32 gotVtxColor = (dataFlags & rpPTANKDFLAGVTXCOLOR) != 0;
    RwInt32 gotVtx2TexCoords = (dataFlags & rpPTANKDFLAGVTX2TEXCOORDS) != 0;
    RwInt32 gotVtx4TexCoords = (dataFlags & rpPTANKDFLAGVTX4TEXCOORDS) != 0;
    RwUInt32 size = 0;
    RwUInt32 tmpSize;
    RwUInt8 *data;
    RwUInt8 *alignedData;

    ptankGlobal->publicData.format.dataFlags &= ~rpPTANKDFLAGSTREAMS;
    ptankGlobal->publicData.format.numClusters = 0;
    ptankGlobal->lockFlags = 0;

    if (gotPosition == TRUE) {
        ptankGlobal->publicData.format.numClusters++;
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAGPOSITION;
        size += datasize[PTANKCLUSTERPOSITION] * ptankGlobal->maxPCount;
    }
    if (gotMatrix == TRUE) {
        ptankGlobal->publicData.format.numClusters++;
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAGMATRIX;
        size += datasize[PTANKCLUSTERMATRIX] * ptankGlobal->maxPCount;
    }
    if (gotNormal == TRUE) {
        ptankGlobal->publicData.format.numClusters++;
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAGNORMAL;
        size += datasize[PTANKCLUSTERNORMAL] * ptankGlobal->maxPCount;
    }
    if (gotSize == TRUE) {
        ptankGlobal->publicData.format.numClusters++;
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAGSIZE;
        size += datasize[PTANKCLUSTERSIZE] * ptankGlobal->maxPCount;
    }
    if (gotColor == TRUE) {
        ptankGlobal->publicData.format.numClusters++;
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAGCOLOR;
        size += datasize[PTANKCLUSTERCOLOR] * ptankGlobal->maxPCount;
    }
    if (gotVtxColor == TRUE) {
        ptankGlobal->publicData.format.numClusters++;
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAGVTXCOLOR;
        size += datasize[PTANKCLUSTERVTXCOLOR] * ptankGlobal->maxPCount;
    }
    if (got2DRotate == TRUE) {
        ptankGlobal->publicData.format.numClusters++;
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAG2DROTATE;
        size += datasize[PTANKCLUSTER2DROTATE] * ptankGlobal->maxPCount;
    }
    if (gotVtx2TexCoords == TRUE) {
        ptankGlobal->publicData.format.numClusters++;
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAGVTX2TEXCOORDS;
        size += datasize[PTANKCLUSTERVTX2TEXCOORDS] * ptankGlobal->maxPCount;
    }
    if (gotVtx4TexCoords == TRUE) {
        ptankGlobal->publicData.format.numClusters++;
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAGVTX4TEXCOORDS;
        size += datasize[PTANKCLUSTERVTX4TEXCOORDS] * ptankGlobal->maxPCount;
    }

    /* 16 bytes of slack to align the streams */
    data = RwMalloc(size + 16, rwMEMHINT_PTANK);
    if (data != NULL) {
        alignedData = (RwUInt8 *)(((uintptr_t)data + 15) & ~(uintptr_t)15);
        tmpSize = 0;

        if (gotPosition == TRUE) {
            ptankGlobal->publicData.clusters[PTANKCLUSTERPOSITION].data = alignedData;
            ptankGlobal->publicData.clusters[PTANKCLUSTERPOSITION].stride = sizeof(RwV3d);
            tmpSize += datasize[PTANKCLUSTERPOSITION] * ptankGlobal->maxPCount;
        }
        if (gotMatrix == TRUE) {
            ptankGlobal->publicData.clusters[PTANKCLUSTERMATRIX].data = alignedData + tmpSize;
            ptankGlobal->publicData.clusters[PTANKCLUSTERMATRIX].stride = sizeof(RwMatrix);
            tmpSize += datasize[PTANKCLUSTERMATRIX] * ptankGlobal->maxPCount;
        }
        if (gotNormal == TRUE) {
            ptankGlobal->publicData.clusters[PTANKCLUSTERNORMAL].data = alignedData + tmpSize;
            ptankGlobal->publicData.clusters[PTANKCLUSTERNORMAL].stride = sizeof(RwV3d);
            tmpSize += datasize[PTANKCLUSTERNORMAL] * ptankGlobal->maxPCount;
        }
        if (gotSize == TRUE) {
            ptankGlobal->publicData.clusters[PTANKCLUSTERSIZE].data = alignedData + tmpSize;
            ptankGlobal->publicData.clusters[PTANKCLUSTERSIZE].stride = sizeof(RwV2d);
            tmpSize += datasize[PTANKCLUSTERSIZE] * ptankGlobal->maxPCount;
        }
        if (gotColor == TRUE) {
            ptankGlobal->publicData.clusters[PTANKCLUSTERCOLOR].data = alignedData + tmpSize;
            ptankGlobal->publicData.clusters[PTANKCLUSTERCOLOR].stride = sizeof(RwRGBA);
            tmpSize += datasize[PTANKCLUSTERCOLOR] * ptankGlobal->maxPCount;
        }
        if (gotVtxColor == TRUE) {
            ptankGlobal->publicData.clusters[PTANKCLUSTERVTXCOLOR].data = alignedData + tmpSize;
            ptankGlobal->publicData.clusters[PTANKCLUSTERVTXCOLOR].stride = 4 * sizeof(RwRGBA);
            tmpSize += datasize[PTANKCLUSTERVTXCOLOR] * ptankGlobal->maxPCount;
        }
        if (got2DRotate == TRUE) {
            ptankGlobal->publicData.clusters[PTANKCLUSTER2DROTATE].data = alignedData + tmpSize;
            ptankGlobal->publicData.clusters[PTANKCLUSTER2DROTATE].stride = sizeof(RwReal);
            tmpSize += datasize[PTANKCLUSTER2DROTATE] * ptankGlobal->maxPCount;
        }
        if (gotVtx2TexCoords == TRUE) {
            ptankGlobal->publicData.clusters[PTANKCLUSTERVTX2TEXCOORDS].data =
                alignedData + tmpSize;
            ptankGlobal->publicData.clusters[PTANKCLUSTERVTX2TEXCOORDS].stride =
                2 * sizeof(RwTexCoords);
            tmpSize += datasize[PTANKCLUSTERVTX2TEXCOORDS] * ptankGlobal->maxPCount;
        }
        if (gotVtx4TexCoords == TRUE) {
            ptankGlobal->publicData.clusters[PTANKCLUSTERVTX4TEXCOORDS].data =
                alignedData + tmpSize;
            ptankGlobal->publicData.clusters[PTANKCLUSTERVTX4TEXCOORDS].stride =
                4 * sizeof(RwTexCoords);
            tmpSize += datasize[PTANKCLUSTERVTX4TEXCOORDS] * ptankGlobal->maxPCount;
        }

        ptankGlobal->publicData.format.stride = 0;
        result = TRUE;
        ptankGlobal->rawdata = data;
    }
    return result;
}

/* Allocates the streams of a tank interleaved in one structure per particle */
static RwBool rpPTankSStructAlloc(RpPTankAtomicExtPrv *ptankGlobal, RwUInt32 dataFlags,
                                  RwUInt32 platFlags) {
    RwBool result = FALSE;
    RwInt32 gotPosition = (dataFlags & rpPTANKDFLAGPOSITION) != 0;
    RwInt32 gotColor = (dataFlags & rpPTANKDFLAGCOLOR) != 0;
    RwInt32 gotSize = (dataFlags & rpPTANKDFLAGSIZE) != 0;
    RwInt32 gotMatrix = (dataFlags & rpPTANKDFLAGMATRIX) != 0;
    RwInt32 gotNormal = (dataFlags & rpPTANKDFLAGNORMAL) != 0;
    RwInt32 got2DRotate = (dataFlags & rpPTANKDFLAG2DROTATE) != 0;
    RwInt32 gotVtxColor = (dataFlags & rpPTANKDFLAGVTXCOLOR) != 0;
    RwInt32 gotVtx2TexCoords = (dataFlags & rpPTANKDFLAGVTX2TEXCOORDS) != 0;
    RwInt32 gotVtx4TexCoords = (dataFlags & rpPTANKDFLAGVTX4TEXCOORDS) != 0;
    RwUInt32 size = 0;
    RwUInt32 tmpSize;
    RwUInt8 *data;
    RwUInt8 *alignedData;

    ptankGlobal->publicData.format.dataFlags &= ~rpPTANKDFLAGSTREAMS;
    ptankGlobal->publicData.format.numClusters = 0;

    if (gotPosition == TRUE) {
        ptankGlobal->publicData.format.numClusters++;
        size += datasize[PTANKCLUSTERPOSITION];
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAGPOSITION;
    }
    if (gotMatrix == TRUE) {
        ptankGlobal->publicData.format.numClusters++;
        size += datasize[PTANKCLUSTERMATRIX];
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAGMATRIX;
    }
    if (gotNormal == TRUE) {
        ptankGlobal->publicData.format.numClusters++;
        size += datasize[PTANKCLUSTERNORMAL];
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAGNORMAL;
    }
    if (gotSize == TRUE) {
        ptankGlobal->publicData.format.numClusters++;
        size += datasize[PTANKCLUSTERSIZE];
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAGSIZE;
    }
    if (gotColor == TRUE) {
        ptankGlobal->publicData.format.numClusters++;
        size += datasize[PTANKCLUSTERCOLOR];
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAGCOLOR;
    }
    if (gotVtxColor == TRUE) {
        ptankGlobal->publicData.format.numClusters++;
        size += datasize[PTANKCLUSTERVTXCOLOR];
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAGVTXCOLOR;
    }
    if (got2DRotate == TRUE) {
        ptankGlobal->publicData.format.numClusters++;
        size += datasize[PTANKCLUSTER2DROTATE];
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAG2DROTATE;
    }
    if (gotVtx2TexCoords == TRUE) {
        ptankGlobal->publicData.format.numClusters++;
        size += datasize[PTANKCLUSTERVTX2TEXCOORDS];
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAGVTX2TEXCOORDS;
    }
    if (gotVtx4TexCoords == TRUE) {
        ptankGlobal->publicData.format.numClusters++;
        size += datasize[PTANKCLUSTERVTX4TEXCOORDS];
        ptankGlobal->publicData.format.dataFlags |= rpPTANKDFLAGVTX4TEXCOORDS;
    }

    /* matrices are read as words */
    if (gotMatrix) {
        size = (size + 3) & ~3;
    }
    ptankGlobal->publicData.format.stride = size;

    /* 16 bytes of slack to align the structures */
    data = RwMalloc(size * ptankGlobal->maxPCount + 16, rwMEMHINTDUR_EVENT);
    if (data != NULL) {
        alignedData = (RwUInt8 *)(((uintptr_t)data + 15) & ~(uintptr_t)15);
        tmpSize = 0;

        if (gotPosition == TRUE) {
            ptankGlobal->publicData.clusters[PTANKCLUSTERPOSITION].data = alignedData;
            ptankGlobal->publicData.clusters[PTANKCLUSTERPOSITION].stride =
                ptankGlobal->publicData.format.stride;
            tmpSize = datasize[PTANKCLUSTERPOSITION];
        }
        if (gotMatrix == TRUE) {
            ptankGlobal->publicData.clusters[PTANKCLUSTERMATRIX].data = alignedData + tmpSize;
            ptankGlobal->publicData.clusters[PTANKCLUSTERMATRIX].stride =
                ptankGlobal->publicData.format.stride;
            tmpSize += datasize[PTANKCLUSTERMATRIX];
        }
        if (gotNormal == TRUE) {
            ptankGlobal->publicData.clusters[PTANKCLUSTERNORMAL].data = alignedData + tmpSize;
            ptankGlobal->publicData.clusters[PTANKCLUSTERNORMAL].stride =
                ptankGlobal->publicData.format.stride;
            tmpSize += datasize[PTANKCLUSTERNORMAL];
        }
        if (gotSize == TRUE) {
            ptankGlobal->publicData.clusters[PTANKCLUSTERSIZE].data = alignedData + tmpSize;
            ptankGlobal->publicData.clusters[PTANKCLUSTERSIZE].stride =
                ptankGlobal->publicData.format.stride;
            tmpSize += datasize[PTANKCLUSTERSIZE];
        }
        if (gotColor == TRUE) {
            ptankGlobal->publicData.clusters[PTANKCLUSTERCOLOR].data = alignedData + tmpSize;
            ptankGlobal->publicData.clusters[PTANKCLUSTERCOLOR].stride =
                ptankGlobal->publicData.format.stride;
            tmpSize += datasize[PTANKCLUSTERCOLOR];
        }
        if (gotVtxColor == TRUE) {
            ptankGlobal->publicData.clusters[PTANKCLUSTERVTXCOLOR].data = alignedData + tmpSize;
            ptankGlobal->publicData.clusters[PTANKCLUSTERVTXCOLOR].stride =
                ptankGlobal->publicData.format.stride;
            tmpSize += datasize[PTANKCLUSTERVTXCOLOR];
        }
        if (got2DRotate == TRUE) {
            ptankGlobal->publicData.clusters[PTANKCLUSTER2DROTATE].data = alignedData + tmpSize;
            ptankGlobal->publicData.clusters[PTANKCLUSTER2DROTATE].stride =
                ptankGlobal->publicData.format.stride;
            tmpSize += datasize[PTANKCLUSTER2DROTATE];
        }
        if (gotVtx2TexCoords == TRUE) {
            ptankGlobal->publicData.clusters[PTANKCLUSTERVTX2TEXCOORDS].data =
                alignedData + tmpSize;
            ptankGlobal->publicData.clusters[PTANKCLUSTERVTX2TEXCOORDS].stride =
                ptankGlobal->publicData.format.stride;
            tmpSize += datasize[PTANKCLUSTERVTX2TEXCOORDS];
        }
        if (gotVtx4TexCoords == TRUE) {
            ptankGlobal->publicData.clusters[PTANKCLUSTERVTX4TEXCOORDS].data =
                alignedData + tmpSize;
            ptankGlobal->publicData.clusters[PTANKCLUSTERVTX4TEXCOORDS].stride =
                ptankGlobal->publicData.format.stride;
            tmpSize += datasize[PTANKCLUSTERVTX4TEXCOORDS];
        }

        ptankGlobal->rawdata = data;
        result = TRUE;
    }
    return result;
}

/* Resolves conflicting data flags: a matrix replaces the position, size and rotation, and the
 * layout defaults to interleaved. A stream with its constant also set leaves only that constant
 * flag: the mask keeps the flag rather than clearing it. */
static RwUInt32 rpPTankValidateFlag(RwUInt32 dataFlags) {
    RwUInt32 result = dataFlags;
    RwInt32 gotPosition = (dataFlags & rpPTANKDFLAGPOSITION) != 0;
    RwInt32 gotColor = (dataFlags & rpPTANKDFLAGCOLOR) != 0;
    RwInt32 gotSize = (dataFlags & rpPTANKDFLAGSIZE) != 0;
    RwInt32 gotMatrix = (dataFlags & rpPTANKDFLAGMATRIX) != 0;
    RwInt32 gotNormal = (dataFlags & rpPTANKDFLAGNORMAL) != 0;
    RwInt32 got2DRotate = (dataFlags & rpPTANKDFLAG2DROTATE) != 0;
    RwInt32 gotVtxColor = (dataFlags & rpPTANKDFLAGVTXCOLOR) != 0;
    RwInt32 gotVtx2TexCoords = (dataFlags & rpPTANKDFLAGVTX2TEXCOORDS) != 0;
    RwInt32 gotVtx4TexCoords = (dataFlags & rpPTANKDFLAGVTX4TEXCOORDS) != 0;
    RwInt32 gotCMatrix = (dataFlags & rpPTANKDFLAGCNSMATRIX) != 0;
    RwInt32 gotC2DRotate = (dataFlags & rpPTANKDFLAGCNS2DROTATE) != 0;
    RwInt32 gotCVtxColor = (dataFlags & rpPTANKDFLAGCNSVTXCOLOR) != 0;
    RwInt32 gotCVtx2TexCoords = (dataFlags & rpPTANKDFLAGCNSVTX2TEXCOORDS) != 0;
    RwInt32 gotCVtx4TexCoords = (dataFlags & rpPTANKDFLAGCNSVTX4TEXCOORDS) != 0;

    if (gotMatrix == TRUE && gotCMatrix == TRUE) {
        result &= rpPTANKDFLAGCNSMATRIX;
    }
    if (got2DRotate == TRUE && gotC2DRotate == TRUE) {
        result &= rpPTANKDFLAGCNS2DROTATE;
    }
    if (gotVtxColor == TRUE && gotCVtxColor == TRUE) {
        result &= rpPTANKDFLAGCNSVTXCOLOR;
    }
    if (gotVtx2TexCoords == TRUE && gotCVtx2TexCoords == TRUE) {
        result &= rpPTANKDFLAGCNSVTX2TEXCOORDS;
    }
    if (gotVtx4TexCoords == TRUE && gotCVtx4TexCoords == TRUE) {
        result &= rpPTANKDFLAGCNSVTX4TEXCOORDS;
    }
    if (gotMatrix == TRUE && gotPosition == TRUE) {
        result &= ~rpPTANKDFLAGPOSITION;
    }
    if (gotMatrix == TRUE && gotSize == TRUE) {
        result &= ~rpPTANKDFLAGSIZE;
    }
    if (gotMatrix == TRUE && got2DRotate == TRUE) {
        result &= ~rpPTANKDFLAG2DROTATE;
    }
    if (gotMatrix == FALSE && gotPosition == FALSE) {
        result |= rpPTANKDFLAGPOSITION;
    }
    if ((result & (rpPTANKDFLAGARRAY | rpPTANKDFLAGSTRUCTURE)) == 0) {
        result |= rpPTANKDFLAGSTRUCTURE;
    }
    return result;
}

/* The render callback of a tank atomic: instances and renders its active particles */
static RpAtomic *rpPTankAtomicRenderCB(RpAtomic *atomic) {
    RwBool callDefault = TRUE;
    RpPTankAtomicExtPrv *ptankGlobal = PTANKEXT(atomic);

    if (ptankGlobal->actPCount > 0) {
        if (ptankGlobal->ptankCallBacks.instance != NULL) {
            ptankGlobal->ptankCallBacks.instance(atomic, &ptankGlobal->publicData,
                                                 ptankGlobal->actPCount, ptankGlobal->instFlags);
            ptankGlobal->instFlags = 0;
        }
        if (ptankGlobal->ptankCallBacks.render != NULL) {
            callDefault = ptankGlobal->ptankCallBacks.render(atomic, &ptankGlobal->publicData,
                                                             ptankGlobal->actPCount);
        }
        if (callDefault == TRUE) {
            ptankGlobal->defaultRenderCB(atomic);
        }
    }
    return atomic;
}

/* Creates a tank atomic with the default callbacks */
RpAtomic *RpPTankAtomicCreate(RwInt32 maxParticleNum, RwUInt32 dataFlags, RwUInt32 platFlags) {
    RpAtomic *atomic = _rpPTankAtomicCreateCustom(maxParticleNum, rpPTankValidateFlag(dataFlags),
                                                  platFlags, &defaultCB);

    return atomic;
}

/* Creates a tank atomic with the given callbacks */
RpAtomic *_rpPTankAtomicCreateCustom(RwInt32 maxParticleNum, RwUInt32 dataFlags, RwUInt32 platFlags,
                                     RpPTankCallBacks *callbacks) {
    RwBool aResult = FALSE;
    RpAtomic *atomic;
    RpPTankAtomicExtPrv *ptankGlobal;

    atomic = RpAtomicCreate();
    if (atomic != NULL) {
        ptankGlobal = RwMalloc(sizeof(RpPTankAtomicExtPrv), rwMEMHINT_PTANK);
        if (ptankGlobal != NULL) {
            ptankGlobal->defaultRenderCB = atomic->renderCallBack;
            RpAtomicSetRenderCallBack(atomic, rpPTankAtomicRenderCB);

            ptankGlobal->maxPCount = maxParticleNum;
            ptankGlobal->actPCount = 0;
            ptankGlobal->publicData.format.dataFlags = dataFlags;
            ptankGlobal->platFlags = platFlags;
            ptankGlobal->instFlags = 0xFFFFFFFF;
            ptankGlobal->lockFlags = 0;
            ptankGlobal->rawdata = NULL;
            PTANKEXT(atomic) = ptankGlobal;
            memcpy(&ptankGlobal->ptankCallBacks, callbacks, sizeof(RpPTankCallBacks));

            if (ptankGlobal->ptankCallBacks.alloc != NULL) {
                ptankGlobal->rawdata = ptankGlobal->ptankCallBacks.alloc(
                    &ptankGlobal->publicData, ptankGlobal->maxPCount, dataFlags, platFlags);
            } else if ((dataFlags & rpPTANKDFLAGSTRUCTURE) == rpPTANKDFLAGSTRUCTURE) {
                aResult = rpPTankSStructAlloc(ptankGlobal, dataFlags, platFlags);
            } else {
                aResult = rpPTankAStructAlloc(ptankGlobal, dataFlags, platFlags);
            }

            if (aResult == TRUE || ptankGlobal->rawdata != NULL) {
                if (ptankGlobal->ptankCallBacks.create(atomic, &ptankGlobal->publicData,
                                                       ptankGlobal->maxPCount, dataFlags,
                                                       platFlags) == TRUE) {
                    RwV2d center = {0.0f, 0.0f};
                    RwV2d size = {1.0f, 1.0f};
                    RwRGBA color = {0, 0, 0, 255};
                    RwTexCoords uv[4] = {{0.0f, 0.0f}, {0.0f, 1.0f}, {1.0f, 1.0f}, {1.0f, 0.0f}};

                    RpMaterialSetTexture(atomic->geometry->matList.materials[0], NULL);

                    ptankGlobal->publicData.cSize = size;
                    ptankGlobal->publicData.cRotate = 0.0f;
                    ptankGlobal->publicData.cCenter = center;
                    RwMatrixSetIdentity(&ptankGlobal->publicData.cMatrix);
                    ptankGlobal->publicData.cColor = color;
                    ptankGlobal->publicData.cVtxColor[0] = color;
                    ptankGlobal->publicData.cVtxColor[1] = color;
                    ptankGlobal->publicData.cVtxColor[2] = color;
                    ptankGlobal->publicData.cVtxColor[3] = color;
                    ptankGlobal->publicData.cUV[0] = uv[0];
                    ptankGlobal->publicData.cUV[1] = uv[1];
                    ptankGlobal->publicData.cUV[2] = uv[2];
                    ptankGlobal->publicData.cUV[3] = uv[3];

                    RwRenderStateGet(rwRENDERSTATESRCBLEND, &ptankGlobal->publicData.srcBlend);
                    RwRenderStateGet(rwRENDERSTATEDESTBLEND, &ptankGlobal->publicData.dstBlend);
                    RwRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE,
                                     &ptankGlobal->publicData.vertexAlphaBlend);
                    return atomic;
                }
            }
        }
    }
    RpAtomicDestroy(atomic);
    return NULL;
}

/* Destroys a tank atomic */
void RpPTankAtomicDestroy(RpAtomic *ptank) {
    RpAtomicDestroy(ptank);
}

/* Locks one stream of a tank; locking for writing marks it for instancing */
RwBool RpPTankAtomicLock(RpAtomic *atomic, RpPTankLockStruct *dst, RwUInt32 dataFlags,
                         RpPTankLockFlags lockFlag) {
    RpPTankData *ptankGlobal = &PTANKEXT(atomic)->publicData;

    if ((ptankGlobal->format.dataFlags & dataFlags) == 0) {
        dst->data = NULL;
        dst->stride = 0;
        return FALSE;
    }

    switch (dataFlags) {
    case rpPTANKDFLAGPOSITION:
        *dst = ptankGlobal->clusters[PTANKCLUSTERPOSITION];
        break;
    case rpPTANKDFLAGCOLOR:
        *dst = ptankGlobal->clusters[PTANKCLUSTERCOLOR];
        break;
    case rpPTANKDFLAGSIZE:
        *dst = ptankGlobal->clusters[PTANKCLUSTERSIZE];
        break;
    case rpPTANKDFLAGMATRIX:
        *dst = ptankGlobal->clusters[PTANKCLUSTERMATRIX];
        break;
    case rpPTANKDFLAGNORMAL:
        *dst = ptankGlobal->clusters[PTANKCLUSTERNORMAL];
        break;
    case rpPTANKDFLAG2DROTATE:
        *dst = ptankGlobal->clusters[PTANKCLUSTER2DROTATE];
        break;
    case rpPTANKDFLAGVTXCOLOR:
        *dst = ptankGlobal->clusters[PTANKCLUSTERVTXCOLOR];
        break;
    case rpPTANKDFLAGVTX2TEXCOORDS:
        *dst = ptankGlobal->clusters[PTANKCLUSTERVTX2TEXCOORDS];
        break;
    case rpPTANKDFLAGVTX4TEXCOORDS:
        *dst = ptankGlobal->clusters[PTANKCLUSTERVTX4TEXCOORDS];
        break;
    }

    if (ptankGlobal->format.stride != 0) {
        dst->stride = ptankGlobal->format.stride;
    }

    if (dst->data != NULL && (lockFlag & rpPTANKLOCKWRITE) == rpPTANKLOCKWRITE) {
        PTANKEXT(atomic)->lockFlags |= lockFlag | dataFlags;
    }
    return TRUE;
}

/* Unlocks a tank: the streams written while locked are instanced before the next render */
RpAtomic *RpPTankAtomicUnlock(RpAtomic *atomic) {
    RpPTankAtomicExtPrv *ptankGlobal = PTANKEXT(atomic);

    ptankGlobal->instFlags |= ptankGlobal->lockFlags;
    ptankGlobal->lockFlags = 0;
    return atomic;
}
