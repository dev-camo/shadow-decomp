/* RenderWare particle tank plugin (plugin ID 0x12F): the atomic plugin data, tank creation with
 * its stream layouts, the tank's render callback, and stream locking. */
#include "rw/rpptank.h"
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
    RpAtomic *atomic = object;

    if (PTANKEXT(atomic) != NULL) {
        RpMaterialSetTexture(atomic->geometry->matList.materials[0], NULL);
        if (PTANKEXT(atomic)->rawdata != NULL) {
            RwFree(PTANKEXT(atomic)->rawdata);
        }
        RwFree(PTANKEXT(atomic));
        PTANKEXT(atomic) = NULL;
    }
    return atomic;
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
static RwBool rpPTankAStructAlloc(RpPTankAtomicExtPrv *ptank, RwUInt32 dataFlags,
                                  RwUInt32 platFlags) {
    RwInt32 hasPosition = (dataFlags & rpPTANKDFLAGPOSITION) != 0;
    RwBool result = FALSE;
    RwInt32 hasColor = (dataFlags & rpPTANKDFLAGCOLOR) != 0;
    RwInt32 hasSize = (dataFlags & rpPTANKDFLAGSIZE) != 0;
    RwInt32 hasMatrix = (dataFlags & rpPTANKDFLAGMATRIX) != 0;
    RwInt32 hasNormal = (dataFlags & rpPTANKDFLAGNORMAL) != 0;
    RwInt32 hasRotate = (dataFlags & rpPTANKDFLAG2DROTATE) != 0;
    RwInt32 hasVtxColor = (dataFlags & rpPTANKDFLAGVTXCOLOR) != 0;
    RwInt32 hasVtx2TexCoords = (dataFlags & rpPTANKDFLAGVTX2TEXCOORDS) != 0;
    RwInt32 hasVtx4TexCoords = (dataFlags & rpPTANKDFLAGVTX4TEXCOORDS) != 0;
    RwInt32 size = 0;
    RwUInt8 *mem;
    RwInt32 offset;
    RwUInt8 *data;

    ptank->publicData.format.dataFlags &= ~rpPTANKDFLAGSTREAMS;
    ptank->publicData.format.numClusters = 0;
    ptank->lockFlags = 0;

    if (hasPosition == TRUE) {
        ptank->publicData.format.numClusters++;
        ptank->publicData.format.dataFlags |= rpPTANKDFLAGPOSITION;
        size += datasize[PTANKCLUSTERPOSITION] * ptank->maxPCount;
    }
    if (hasMatrix == TRUE) {
        ptank->publicData.format.numClusters++;
        ptank->publicData.format.dataFlags |= rpPTANKDFLAGMATRIX;
        size += datasize[PTANKCLUSTERMATRIX] * ptank->maxPCount;
    }
    if (hasNormal == TRUE) {
        ptank->publicData.format.numClusters++;
        ptank->publicData.format.dataFlags |= rpPTANKDFLAGNORMAL;
        size += datasize[PTANKCLUSTERNORMAL] * ptank->maxPCount;
    }
    if (hasSize == TRUE) {
        ptank->publicData.format.numClusters++;
        ptank->publicData.format.dataFlags |= rpPTANKDFLAGSIZE;
        size += datasize[PTANKCLUSTERSIZE] * ptank->maxPCount;
    }
    if (hasColor == TRUE) {
        ptank->publicData.format.numClusters++;
        ptank->publicData.format.dataFlags |= rpPTANKDFLAGCOLOR;
        size += datasize[PTANKCLUSTERCOLOR] * ptank->maxPCount;
    }
    if (hasVtxColor == TRUE) {
        ptank->publicData.format.numClusters++;
        ptank->publicData.format.dataFlags |= rpPTANKDFLAGVTXCOLOR;
        size += datasize[PTANKCLUSTERVTXCOLOR] * ptank->maxPCount;
    }
    if (hasRotate == TRUE) {
        ptank->publicData.format.numClusters++;
        ptank->publicData.format.dataFlags |= rpPTANKDFLAG2DROTATE;
        size += datasize[PTANKCLUSTER2DROTATE] * ptank->maxPCount;
    }
    if (hasVtx2TexCoords == TRUE) {
        ptank->publicData.format.numClusters++;
        ptank->publicData.format.dataFlags |= rpPTANKDFLAGVTX2TEXCOORDS;
        size += datasize[PTANKCLUSTERVTX2TEXCOORDS] * ptank->maxPCount;
    }
    if (hasVtx4TexCoords == TRUE) {
        ptank->publicData.format.numClusters++;
        ptank->publicData.format.dataFlags |= rpPTANKDFLAGVTX4TEXCOORDS;
        size += datasize[PTANKCLUSTERVTX4TEXCOORDS] * ptank->maxPCount;
    }

    /* 16 bytes of slack to align the streams */
    mem = RwMalloc(size + 16, rwMEMHINT_PTANK);
    if (mem != NULL) {
        data = (RwUInt8 *)(((RwUInt32)mem + 15) & ~15);
        offset = 0;

        if (hasPosition == TRUE) {
            ptank->publicData.clusters[PTANKCLUSTERPOSITION].data = data;
            ptank->publicData.clusters[PTANKCLUSTERPOSITION].stride = sizeof(RwV3d);
            offset += datasize[PTANKCLUSTERPOSITION] * ptank->maxPCount;
        }
        if (hasMatrix == TRUE) {
            ptank->publicData.clusters[PTANKCLUSTERMATRIX].data = data + offset;
            ptank->publicData.clusters[PTANKCLUSTERMATRIX].stride = sizeof(RwMatrix);
            offset += datasize[PTANKCLUSTERMATRIX] * ptank->maxPCount;
        }
        if (hasNormal == TRUE) {
            ptank->publicData.clusters[PTANKCLUSTERNORMAL].data = data + offset;
            ptank->publicData.clusters[PTANKCLUSTERNORMAL].stride = sizeof(RwV3d);
            offset += datasize[PTANKCLUSTERNORMAL] * ptank->maxPCount;
        }
        if (hasSize == TRUE) {
            ptank->publicData.clusters[PTANKCLUSTERSIZE].data = data + offset;
            ptank->publicData.clusters[PTANKCLUSTERSIZE].stride = sizeof(RwV2d);
            offset += datasize[PTANKCLUSTERSIZE] * ptank->maxPCount;
        }
        if (hasColor == TRUE) {
            ptank->publicData.clusters[PTANKCLUSTERCOLOR].data = data + offset;
            ptank->publicData.clusters[PTANKCLUSTERCOLOR].stride = sizeof(RwRGBA);
            offset += datasize[PTANKCLUSTERCOLOR] * ptank->maxPCount;
        }
        if (hasVtxColor == TRUE) {
            ptank->publicData.clusters[PTANKCLUSTERVTXCOLOR].data = data + offset;
            ptank->publicData.clusters[PTANKCLUSTERVTXCOLOR].stride = 4 * sizeof(RwRGBA);
            offset += datasize[PTANKCLUSTERVTXCOLOR] * ptank->maxPCount;
        }
        if (hasRotate == TRUE) {
            ptank->publicData.clusters[PTANKCLUSTER2DROTATE].data = data + offset;
            ptank->publicData.clusters[PTANKCLUSTER2DROTATE].stride = sizeof(RwReal);
            offset += datasize[PTANKCLUSTER2DROTATE] * ptank->maxPCount;
        }
        if (hasVtx2TexCoords == TRUE) {
            ptank->publicData.clusters[PTANKCLUSTERVTX2TEXCOORDS].data = data + offset;
            ptank->publicData.clusters[PTANKCLUSTERVTX2TEXCOORDS].stride = 2 * sizeof(RwTexCoords);
            offset += datasize[PTANKCLUSTERVTX2TEXCOORDS] * ptank->maxPCount;
        }
        if (hasVtx4TexCoords == TRUE) {
            ptank->publicData.clusters[PTANKCLUSTERVTX4TEXCOORDS].data = data + offset;
            ptank->publicData.clusters[PTANKCLUSTERVTX4TEXCOORDS].stride = 4 * sizeof(RwTexCoords);
            offset += datasize[PTANKCLUSTERVTX4TEXCOORDS] * ptank->maxPCount;
        }

        ptank->publicData.format.stride = 0;
        result = TRUE;
        ptank->rawdata = mem;
    }
    return result;
}

/* Allocates the streams of a tank interleaved in one structure per particle */
static RwBool rpPTankSStructAlloc(RpPTankAtomicExtPrv *ptank, RwUInt32 dataFlags,
                                  RwUInt32 platFlags) {
    RwInt32 hasPosition = (dataFlags & rpPTANKDFLAGPOSITION) != 0;
    RwBool result = FALSE;
    RwInt32 hasColor = (dataFlags & rpPTANKDFLAGCOLOR) != 0;
    RwInt32 hasSize = (dataFlags & rpPTANKDFLAGSIZE) != 0;
    RwInt32 hasMatrix = (dataFlags & rpPTANKDFLAGMATRIX) != 0;
    RwInt32 hasNormal = (dataFlags & rpPTANKDFLAGNORMAL) != 0;
    RwInt32 hasRotate = (dataFlags & rpPTANKDFLAG2DROTATE) != 0;
    RwInt32 hasVtxColor = (dataFlags & rpPTANKDFLAGVTXCOLOR) != 0;
    RwInt32 hasVtx2TexCoords = (dataFlags & rpPTANKDFLAGVTX2TEXCOORDS) != 0;
    RwInt32 hasVtx4TexCoords = (dataFlags & rpPTANKDFLAGVTX4TEXCOORDS) != 0;
    RwInt32 stride = 0;
    RwUInt8 *mem;
    RwInt32 offset;
    RwUInt8 *data;

    ptank->publicData.format.dataFlags &= ~rpPTANKDFLAGSTREAMS;
    ptank->publicData.format.numClusters = 0;

    if (hasPosition == TRUE) {
        ptank->publicData.format.numClusters++;
        stride += datasize[PTANKCLUSTERPOSITION];
        ptank->publicData.format.dataFlags |= rpPTANKDFLAGPOSITION;
    }
    if (hasMatrix == TRUE) {
        ptank->publicData.format.numClusters++;
        stride += datasize[PTANKCLUSTERMATRIX];
        ptank->publicData.format.dataFlags |= rpPTANKDFLAGMATRIX;
    }
    if (hasNormal == TRUE) {
        ptank->publicData.format.numClusters++;
        stride += datasize[PTANKCLUSTERNORMAL];
        ptank->publicData.format.dataFlags |= rpPTANKDFLAGNORMAL;
    }
    if (hasSize == TRUE) {
        ptank->publicData.format.numClusters++;
        stride += datasize[PTANKCLUSTERSIZE];
        ptank->publicData.format.dataFlags |= rpPTANKDFLAGSIZE;
    }
    if (hasColor == TRUE) {
        ptank->publicData.format.numClusters++;
        stride += datasize[PTANKCLUSTERCOLOR];
        ptank->publicData.format.dataFlags |= rpPTANKDFLAGCOLOR;
    }
    if (hasVtxColor == TRUE) {
        ptank->publicData.format.numClusters++;
        stride += datasize[PTANKCLUSTERVTXCOLOR];
        ptank->publicData.format.dataFlags |= rpPTANKDFLAGVTXCOLOR;
    }
    if (hasRotate == TRUE) {
        ptank->publicData.format.numClusters++;
        stride += datasize[PTANKCLUSTER2DROTATE];
        ptank->publicData.format.dataFlags |= rpPTANKDFLAG2DROTATE;
    }
    if (hasVtx2TexCoords == TRUE) {
        ptank->publicData.format.numClusters++;
        stride += datasize[PTANKCLUSTERVTX2TEXCOORDS];
        ptank->publicData.format.dataFlags |= rpPTANKDFLAGVTX2TEXCOORDS;
    }
    if (hasVtx4TexCoords == TRUE) {
        ptank->publicData.format.numClusters++;
        stride += datasize[PTANKCLUSTERVTX4TEXCOORDS];
        ptank->publicData.format.dataFlags |= rpPTANKDFLAGVTX4TEXCOORDS;
    }

    /* matrices are read as words */
    if (hasMatrix) {
        stride = (stride + 3) & ~3;
    }
    ptank->publicData.format.stride = stride;

    /* 16 bytes of slack to align the structures */
    mem = RwMalloc(stride * ptank->maxPCount + 16, rwMEMHINTDUR_EVENT);
    if (mem != NULL) {
        data = (RwUInt8 *)(((RwUInt32)mem + 15) & ~15);
        offset = 0;

        if (hasPosition == TRUE) {
            ptank->publicData.clusters[PTANKCLUSTERPOSITION].data = data;
            ptank->publicData.clusters[PTANKCLUSTERPOSITION].stride =
                ptank->publicData.format.stride;
            offset = datasize[PTANKCLUSTERPOSITION];
        }
        if (hasMatrix == TRUE) {
            ptank->publicData.clusters[PTANKCLUSTERMATRIX].data = data + offset;
            ptank->publicData.clusters[PTANKCLUSTERMATRIX].stride = ptank->publicData.format.stride;
            offset += datasize[PTANKCLUSTERMATRIX];
        }
        if (hasNormal == TRUE) {
            ptank->publicData.clusters[PTANKCLUSTERNORMAL].data = data + offset;
            ptank->publicData.clusters[PTANKCLUSTERNORMAL].stride = ptank->publicData.format.stride;
            offset += datasize[PTANKCLUSTERNORMAL];
        }
        if (hasSize == TRUE) {
            ptank->publicData.clusters[PTANKCLUSTERSIZE].data = data + offset;
            ptank->publicData.clusters[PTANKCLUSTERSIZE].stride = ptank->publicData.format.stride;
            offset += datasize[PTANKCLUSTERSIZE];
        }
        if (hasColor == TRUE) {
            ptank->publicData.clusters[PTANKCLUSTERCOLOR].data = data + offset;
            ptank->publicData.clusters[PTANKCLUSTERCOLOR].stride = ptank->publicData.format.stride;
            offset += datasize[PTANKCLUSTERCOLOR];
        }
        if (hasVtxColor == TRUE) {
            ptank->publicData.clusters[PTANKCLUSTERVTXCOLOR].data = data + offset;
            ptank->publicData.clusters[PTANKCLUSTERVTXCOLOR].stride =
                ptank->publicData.format.stride;
            offset += datasize[PTANKCLUSTERVTXCOLOR];
        }
        if (hasRotate == TRUE) {
            ptank->publicData.clusters[PTANKCLUSTER2DROTATE].data = data + offset;
            ptank->publicData.clusters[PTANKCLUSTER2DROTATE].stride =
                ptank->publicData.format.stride;
            offset += datasize[PTANKCLUSTER2DROTATE];
        }
        if (hasVtx2TexCoords == TRUE) {
            ptank->publicData.clusters[PTANKCLUSTERVTX2TEXCOORDS].data = data + offset;
            ptank->publicData.clusters[PTANKCLUSTERVTX2TEXCOORDS].stride =
                ptank->publicData.format.stride;
            offset += datasize[PTANKCLUSTERVTX2TEXCOORDS];
        }
        if (hasVtx4TexCoords == TRUE) {
            ptank->publicData.clusters[PTANKCLUSTERVTX4TEXCOORDS].data = data + offset;
            ptank->publicData.clusters[PTANKCLUSTERVTX4TEXCOORDS].stride =
                ptank->publicData.format.stride;
            offset += datasize[PTANKCLUSTERVTX4TEXCOORDS];
        }

        ptank->rawdata = mem;
        result = TRUE;
    }
    return result;
}

/* Resolves conflicting data flags: a matrix replaces the position, size and rotation, and the layout
 * defaults to interleaved. A stream with its constant also set leaves only that constant flag: the
 * mask keeps the flag rather than clearing it. */
static RwUInt32 rpPTankValidateFlag(RwUInt32 dataFlags) {
    RwInt32 hasPosition = (dataFlags & rpPTANKDFLAGPOSITION) != 0;
    RwInt32 hasSize = (dataFlags & rpPTANKDFLAGSIZE) != 0;
    RwInt32 hasMatrix = (dataFlags & rpPTANKDFLAGMATRIX) != 0;
    RwInt32 hasRotate = (dataFlags & rpPTANKDFLAG2DROTATE) != 0;
    RwInt32 hasVtxColor = (dataFlags & rpPTANKDFLAGVTXCOLOR) != 0;
    RwInt32 hasVtx2TexCoords = (dataFlags & rpPTANKDFLAGVTX2TEXCOORDS) != 0;
    RwInt32 hasVtx4TexCoords = (dataFlags & rpPTANKDFLAGVTX4TEXCOORDS) != 0;
    RwInt32 hasCnsMatrix = (dataFlags & rpPTANKDFLAGCNSMATRIX) != 0;
    RwInt32 hasCnsRotate = (dataFlags & rpPTANKDFLAGCNS2DROTATE) != 0;
    RwInt32 hasCnsVtxColor = (dataFlags & rpPTANKDFLAGCNSVTXCOLOR) != 0;
    RwInt32 hasCnsVtx2TexCoords = (dataFlags & rpPTANKDFLAGCNSVTX2TEXCOORDS) != 0;
    RwInt32 hasCnsVtx4TexCoords = (dataFlags & rpPTANKDFLAGCNSVTX4TEXCOORDS) != 0;

    if (hasMatrix == TRUE && hasCnsMatrix == TRUE) {
        dataFlags &= rpPTANKDFLAGCNSMATRIX;
    }
    if (hasRotate == TRUE && hasCnsRotate == TRUE) {
        dataFlags &= rpPTANKDFLAGCNS2DROTATE;
    }
    if (hasVtxColor == TRUE && hasCnsVtxColor == TRUE) {
        dataFlags &= rpPTANKDFLAGCNSVTXCOLOR;
    }
    if (hasVtx2TexCoords == TRUE && hasCnsVtx2TexCoords == TRUE) {
        dataFlags &= rpPTANKDFLAGCNSVTX2TEXCOORDS;
    }
    if (hasVtx4TexCoords == TRUE && hasCnsVtx4TexCoords == TRUE) {
        dataFlags &= rpPTANKDFLAGCNSVTX4TEXCOORDS;
    }
    if (hasMatrix == TRUE && hasPosition == TRUE) {
        dataFlags &= ~rpPTANKDFLAGPOSITION;
    }
    if (hasMatrix == TRUE && hasSize == TRUE) {
        dataFlags &= ~rpPTANKDFLAGSIZE;
    }
    if (hasMatrix == TRUE && hasRotate == TRUE) {
        dataFlags &= ~rpPTANKDFLAG2DROTATE;
    }
    if (hasMatrix == FALSE && hasPosition == FALSE) {
        dataFlags |= rpPTANKDFLAGPOSITION;
    }
    if ((dataFlags & (rpPTANKDFLAGARRAY | rpPTANKDFLAGSTRUCTURE)) == 0) {
        dataFlags |= rpPTANKDFLAGSTRUCTURE;
    }
    return dataFlags;
}

/* The render callback of a tank atomic: instances and renders its active particles */
static RpAtomic *rpPTankAtomicRenderCB(RpAtomic *atomic) {
    RwBool render = TRUE;
    RpPTankAtomicExtPrv *ptank = PTANKEXT(atomic);

    if (ptank->actPCount > 0) {
        if (ptank->ptankCallBacks.instance != NULL) {
            ptank->ptankCallBacks.instance(atomic, &ptank->publicData, ptank->actPCount,
                                           ptank->instFlags);
            ptank->instFlags = 0;
        }
        if (ptank->ptankCallBacks.render != NULL) {
            render = ptank->ptankCallBacks.render(atomic, &ptank->publicData, ptank->actPCount);
        }
        if (render == TRUE) {
            ptank->defaultRenderCB(atomic);
        }
    }
    return atomic;
}

/* Creates a tank atomic with the default callbacks */
RpAtomic *RpPTankAtomicCreate(RwInt32 maxPCount, RwUInt32 dataFlags, RwUInt32 platFlags) {
    return _rpPTankAtomicCreateCustom(maxPCount, rpPTankValidateFlag(dataFlags), platFlags,
                                      &defaultCB);
}

/* Creates a tank atomic with the given callbacks */
RpAtomic *_rpPTankAtomicCreateCustom(RwInt32 maxPCount, RwUInt32 dataFlags, RwUInt32 platFlags,
                                     RpPTankCallBacks *callbacks) {
    RwBool allocated = FALSE;
    RpAtomic *atomic;
    RpPTankAtomicExtPrv *ptank;

    atomic = RpAtomicCreate();
    if (atomic != NULL) {
        ptank = RwMalloc(sizeof(RpPTankAtomicExtPrv), rwMEMHINT_PTANK);
        if (ptank != NULL) {
            ptank->defaultRenderCB = atomic->renderCallBack;
            RpAtomicSetRenderCallBack(atomic, rpPTankAtomicRenderCB);

            ptank->maxPCount = maxPCount;
            ptank->actPCount = 0;
            ptank->publicData.format.dataFlags = dataFlags;
            ptank->platFlags = platFlags;
            ptank->instFlags = 0xFFFFFFFF;
            ptank->lockFlags = 0;
            ptank->rawdata = NULL;
            PTANKEXT(atomic) = ptank;
            memcpy(&ptank->ptankCallBacks, callbacks, sizeof(RpPTankCallBacks));

            if (ptank->ptankCallBacks.alloc != NULL) {
                ptank->rawdata = ptank->ptankCallBacks.alloc(&ptank->publicData, ptank->maxPCount,
                                                             dataFlags, platFlags);
            } else if ((dataFlags & rpPTANKDFLAGSTRUCTURE) == rpPTANKDFLAGSTRUCTURE) {
                allocated = rpPTankSStructAlloc(ptank, dataFlags, platFlags);
            } else {
                allocated = rpPTankAStructAlloc(ptank, dataFlags, platFlags);
            }

            if (allocated == TRUE || ptank->rawdata != NULL) {
                if (ptank->ptankCallBacks.create(atomic, &ptank->publicData, ptank->maxPCount,
                                                 dataFlags, platFlags) == TRUE) {
                    RwV2d center = {0.0f, 0.0f};
                    RwV2d size = {1.0f, 1.0f};
                    RwRGBA color = {0, 0, 0, 255};
                    RwTexCoords uv[4] = {{0.0f, 0.0f}, {0.0f, 1.0f}, {1.0f, 1.0f}, {1.0f, 0.0f}};

                    RpMaterialSetTexture(atomic->geometry->matList.materials[0], NULL);

                    ptank->publicData.cSize = size;
                    ptank->publicData.cRotate = 0.0f;
                    ptank->publicData.cCenter = center;
                    RwMatrixSetIdentity(&ptank->publicData.cMatrix);
                    ptank->publicData.cColor = color;
                    ptank->publicData.cVtxColor[0] = color;
                    ptank->publicData.cVtxColor[1] = color;
                    ptank->publicData.cVtxColor[2] = color;
                    ptank->publicData.cVtxColor[3] = color;
                    ptank->publicData.cUV[0] = uv[0];
                    ptank->publicData.cUV[1] = uv[1];
                    ptank->publicData.cUV[2] = uv[2];
                    ptank->publicData.cUV[3] = uv[3];

                    RwRenderStateGet(rwRENDERSTATESRCBLEND, &ptank->publicData.srcBlend);
                    RwRenderStateGet(rwRENDERSTATEDESTBLEND, &ptank->publicData.dstBlend);
                    RwRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE,
                                     &ptank->publicData.vertexAlphaBlend);
                    return atomic;
                }
            }
        }
    }
    RpAtomicDestroy(atomic);
    return NULL;
}

/* Destroys a tank atomic */
RwBool RpPTankAtomicDestroy(RpAtomic *atomic) {
    return RpAtomicDestroy(atomic);
}

/* Locks one stream of a tank; locking for writing marks it for instancing */
RwBool RpPTankAtomicLock(RpAtomic *atomic, RpPTankLockStruct *dst, RwUInt32 dataFlags,
                         RpPTankLockFlags lockFlags) {
    RpPTankAtomicExtPrv *ptank = PTANKEXT(atomic);

    if ((ptank->publicData.format.dataFlags & dataFlags) == 0) {
        dst->data = NULL;
        dst->stride = 0;
        return FALSE;
    }

    switch (dataFlags) {
    case rpPTANKDFLAGPOSITION:
        *dst = ptank->publicData.clusters[PTANKCLUSTERPOSITION];
        break;
    case rpPTANKDFLAGCOLOR:
        *dst = ptank->publicData.clusters[PTANKCLUSTERCOLOR];
        break;
    case rpPTANKDFLAGSIZE:
        *dst = ptank->publicData.clusters[PTANKCLUSTERSIZE];
        break;
    case rpPTANKDFLAGMATRIX:
        *dst = ptank->publicData.clusters[PTANKCLUSTERMATRIX];
        break;
    case rpPTANKDFLAGNORMAL:
        *dst = ptank->publicData.clusters[PTANKCLUSTERNORMAL];
        break;
    case rpPTANKDFLAG2DROTATE:
        *dst = ptank->publicData.clusters[PTANKCLUSTER2DROTATE];
        break;
    case rpPTANKDFLAGVTXCOLOR:
        *dst = ptank->publicData.clusters[PTANKCLUSTERVTXCOLOR];
        break;
    case rpPTANKDFLAGVTX2TEXCOORDS:
        *dst = ptank->publicData.clusters[PTANKCLUSTERVTX2TEXCOORDS];
        break;
    case rpPTANKDFLAGVTX4TEXCOORDS:
        *dst = ptank->publicData.clusters[PTANKCLUSTERVTX4TEXCOORDS];
        break;
    }

    if (ptank->publicData.format.stride != 0) {
        dst->stride = ptank->publicData.format.stride;
    }

    if (dst->data != NULL && (lockFlags & rpPTANKLOCKWRITE) == rpPTANKLOCKWRITE) {
        PTANKEXT(atomic)->lockFlags |= lockFlags | dataFlags;
    }
    return TRUE;
}

/* Unlocks a tank: the streams written while locked are instanced before the next render */
RpAtomic *RpPTankAtomicUnlock(RpAtomic *atomic) {
    RpPTankAtomicExtPrv *ptank = PTANKEXT(atomic);

    ptank->instFlags |= ptank->lockFlags;
    ptank->lockFlags = 0;
    return atomic;
}
