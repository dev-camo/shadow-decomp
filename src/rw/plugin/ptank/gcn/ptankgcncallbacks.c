/* RenderWare particle tank plugin (plugin ID 0x12F), GameCube: the choice of particle kernel, and
 * the default create, instance and render callbacks. */
#include "rw/rpptank.h"
#include <math.h>
#include <string.h>

/* The default callbacks */
RpPTankCallBacks defaultCB = {NULL, _rpPTankGameCubeCreateCallBack,
                              _rpPTankGameCubeInstanceCallBack, _rpPTankGameCubeRenderCallBack};

/* Chooses the particle kernel and the platform flags for the tank's data flags */
static void PTankGameCubeSetupRenderCallback(RpAtomic *atomic) {
    RpPTankAtomicExtPrv *ptank = PTANKEXT(atomic);
    RwUInt32 platFlags = 0;

    ptank->insSetupCB = NULL;
    ptank->insPosCB = NULL;
    ptank->insUVCB = NULL;
    ptank->insColorsCB = NULL;
    ptank->insNormalsCB = NULL;
    ptank->insEndingCB = NULL;

    if (ptank->publicData.format.dataFlags & rpPTANKDFLAGMATRIX) {
        if (ptank->publicData.format.dataFlags & rpPTANKDFLAGUSECENTER) {
            ptank->insPosCB = (PTankInsPosCallBack)_rpPTankGameCubeAsmVtxRender_CC_PPM;
            platFlags |= PTANKPLATFLAGKERNELMATRIXCENTER;
        } else {
            ptank->insPosCB = (PTankInsPosCallBack)_rpPTankGameCubeAsmVtxRender_NC_PPM;
            platFlags |= PTANKPLATFLAGKERNELMATRIX;
        }
    } else if (ptank->publicData.format.dataFlags & rpPTANKDFLAGCNSMATRIX) {
        if (ptank->publicData.format.dataFlags & rpPTANKDFLAGUSECENTER) {
            ptank->insPosCB = (PTankInsPosCallBack)_rpPTankGameCubeAsmVtxRender_CC_CS_NR;
            platFlags |= PTANKPLATFLAGKERNELBASICCENTER;
        } else {
            ptank->insPosCB = (PTankInsPosCallBack)_rpPTankGameCubeAsmVtxRender_NC_CS_NR;
            platFlags |= PTANKPLATFLAGKERNELBASIC;
        }
    } else if (ptank->publicData.format.dataFlags & rpPTANKDFLAG2DROTATE) {
        if (ptank->publicData.format.dataFlags & rpPTANKDFLAGSIZE) {
            if (ptank->publicData.format.dataFlags & rpPTANKDFLAGUSECENTER) {
                ptank->insPosCB = (PTankInsPosCallBack)_rpPTankGameCubeAsmVtxRender_CC_PPS_PPR;
                platFlags |= PTANKPLATFLAGKERNELROTATESIZECENTER;
            } else {
                ptank->insPosCB = (PTankInsPosCallBack)_rpPTankGameCubeAsmVtxRender_NC_PPS_PPR;
                platFlags |= PTANKPLATFLAGKERNELROTATESIZE;
            }
        } else {
            if (ptank->publicData.format.dataFlags & rpPTANKDFLAGUSECENTER) {
                ptank->insPosCB = (PTankInsPosCallBack)_rpPTankGameCubeAsmVtxRender_CC_CS_PPR;
                platFlags |= PTANKPLATFLAGKERNELROTATECENTER;
            } else {
                ptank->insPosCB = (PTankInsPosCallBack)_rpPTankGameCubeAsmVtxRender_NC_CS_PPR;
                platFlags |= PTANKPLATFLAGKERNELROTATE;
            }
        }
    } else if (ptank->publicData.format.dataFlags & rpPTANKDFLAGSIZE) {
        if (ptank->publicData.format.dataFlags & rpPTANKDFLAGUSECENTER) {
            ptank->insPosCB = (PTankInsPosCallBack)_rpPTankGameCubeAsmVtxRender_CC_PPS_NR;
            platFlags |= PTANKPLATFLAGKERNELSIZECENTER;
        } else {
            ptank->insPosCB = (PTankInsPosCallBack)_rpPTankGameCubeAsmVtxRender_NC_PPS_NR;
            platFlags |= PTANKPLATFLAGKERNELSIZE;
        }
    } else {
        if (ptank->publicData.format.dataFlags & rpPTANKDFLAGUSECENTER) {
            ptank->insPosCB = (PTankInsPosCallBack)_rpPTankGameCubeAsmVtxRender_CC_CS_NR;
            platFlags |= PTANKPLATFLAGKERNELBASICCENTER;
        } else {
            ptank->insPosCB = (PTankInsPosCallBack)_rpPTankGameCubeAsmVtxRender_NC_CS_NR;
            platFlags |= PTANKPLATFLAGKERNELBASIC;
        }
    }

    if (ptank->publicData.format.dataFlags & rpPTANKDFLAGVTX2TEXCOORDS) {
        platFlags |= PTANKPLATFLAGVTX2TEXCOORDS;
    } else if (ptank->publicData.format.dataFlags & rpPTANKDFLAGVTX4TEXCOORDS) {
        platFlags |= PTANKPLATFLAGVTX4TEXCOORDS;
    } else if (ptank->publicData.format.dataFlags & rpPTANKDFLAGCNSVTX2TEXCOORDS) {
        platFlags |= PTANKPLATFLAGCNSVTX2TEXCOORDS;
    } else if (ptank->publicData.format.dataFlags & rpPTANKDFLAGCNSVTX4TEXCOORDS) {
        platFlags |= PTANKPLATFLAGCNSVTX4TEXCOORDS;
    }

    if (ptank->publicData.format.dataFlags & rpPTANKDFLAGCOLOR) {
        platFlags |= PTANKPLATFLAGCOLOR;
    } else if (ptank->publicData.format.dataFlags & rpPTANKDFLAGVTXCOLOR) {
        platFlags |= PTANKPLATFLAGVTXCOLOR;
    } else if (ptank->publicData.format.dataFlags & rpPTANKDFLAGCNSVTXCOLOR) {
        platFlags |= PTANKPLATFLAGCNSVTXCOLOR;
    } else {
        platFlags |= PTANKPLATFLAGCNSCOLOR;
    }

    if (ptank->publicData.format.dataFlags & rpPTANKDFLAGNORMAL) {
        platFlags |= PTANKPLATFLAGNORMAL;
    }
    ptank->platFlags = platFlags;
}

/* The default create callback: a one-vertex geometry with one material and one empty mesh, in the
 * tank pipeline */
RwBool _rpPTankGameCubeCreateCallBack(RpAtomic *atomic, RpPTankData *ptankGlobal, RwInt32 maxPCount,
                                      RwUInt32 dataFlags, RwUInt32 platFlags) {
    RpGeometry *geometry;
    RwUInt32 geometryFlags;
    RpGameCubeVtxFmt *format;
    RpMaterial *material;
    RwSurfaceProperties surfaceProps;
    RpTriangle triangle;
    RpMeshHeader *meshHeader;
    RpMesh *mesh;

    format = RpGameCubeVtxFmtCreate();
    geometryFlags = rpGEOMETRYPOSITIONS;
    RpGameCubeVtxFmtSetPosition(format, rpF32, 0);
    if ((dataFlags & rpPTANKDFLAGNORMAL) == rpPTANKDFLAGNORMAL) {
        geometryFlags |= rpGEOMETRYNORMALS | rpGEOMETRYLIGHT;
        RpGameCubeVtxFmtSetNormal(format, rpF32, 0);
    }
    if (dataFlags & (rpPTANKDFLAGCOLOR | rpPTANKDFLAGVTXCOLOR | rpPTANKDFLAGCNSVTXCOLOR)) {
        geometryFlags |= rpGEOMETRYPRELIT;
        RpGameCubeVtxFmtSetPreLight(format, rpRGBA8);
    }
    if (dataFlags & (rpPTANKDFLAGVTX2TEXCOORDS | rpPTANKDFLAGVTX4TEXCOORDS |
                     rpPTANKDFLAGCNSVTX2TEXCOORDS | rpPTANKDFLAGCNSVTX4TEXCOORDS)) {
        geometryFlags |= rpGEOMETRYTEXTURED;
        RpGameCubeVtxFmtSetTexCoord(format, rwTEXTURECOORDINATEINDEX0, rpF32, 0);
    }

    geometry = RpGeometryCreateSpace(1.0f);
    geometry->flags = geometryFlags;
    geometry->numVertices = 1;
    RpGameCubeGeometrySetVtxFmt(geometry, format);
    RpGameCubeVtxFmtDestroy(format);

    material = RpMaterialCreate();
    surfaceProps.ambient = 0.3f;
    surfaceProps.specular = 1.0f;
    surfaceProps.diffuse = 1.0f;
    material->surfaceProps = surfaceProps;
    /* (sic) triangle is an uninitialised scratch value: the call is made for its side effect of
     * adding the material to the geometry's material list, and the material index it writes into
     * the triangle is not used */
    RpGeometryTriangleSetMaterial(geometry, &triangle, material);

    meshHeader = _rpMeshHeaderCreate(sizeof(RpMeshHeader) + sizeof(RpMesh));
    memset(meshHeader, 0, sizeof(RpMeshHeader) + sizeof(RpMesh));
    meshHeader->flags = (meshHeader->flags & ~rpMESHHEADERPRIMMASK) |
                        RPMESHGLOBAL(primTypeToMeshFlags)[rwPRIMTYPEPOINTLIST];
    mesh = (RpMesh *)(meshHeader + 1);
    /* the mesh has no indices: they would start where it does */
    mesh->indices = (RxVertexIndex *)mesh;
    mesh->material = material;
    meshHeader->numMeshes = 1;
    meshHeader->serialNum = _rpMeshGetNextSerialNumber();
    meshHeader->firstMeshOffset = 0;
    meshHeader->totalIndicesInMesh = 0;
    geometry->mesh = meshHeader;

    atomic = RpAtomicSetGeometry(atomic, geometry, 0);
    RpGeometryDestroy(geometry);
    RpMaterialDestroy(material);
    PTankGameCubeSetupRenderCallback(atomic);
    atomic->pipeline = _rxPTankGameCubeRenderPipeline;
    return TRUE;
}

/* The default instance callback: the kernels read the streams while rendering */
RwBool _rpPTankGameCubeInstanceCallBack(RpAtomic *atomic, RpPTankData *ptankGlobal,
                                        RwInt32 actPCount, RwUInt32 instFlags) {
    return TRUE;
}

/* The default render callback: renders the tank facing the current camera with the tank's blend
 * states */
RwBool _rpPTankGameCubeRenderCallBack(RpAtomic *atomic, RpPTankData *ptankGlobal,
                                      RwInt32 actPCount) {
    RpPTankAtomicExtPrv *ptank = PTANKEXT(atomic);
    RwInt32 dataFlags = ptank->publicData.format.dataFlags;
    RwV3d axes[2];
    RwMatrix *ltm;
    RwReal sinRotate;
    RwReal cosRotate;
    RwReal negSin;
    RwBlendFunction srcBlend;
    RwBlendFunction dstBlend;

    if ((dataFlags & rpPTANKDFLAGCNSMATRIX) == rpPTANKDFLAGCNSMATRIX) {
        axes[0] = ptank->publicData.cMatrix.right;
        axes[1] = ptank->publicData.cMatrix.up;
    } else {
        ltm = RwFrameGetLTM(RwCameraGetFrame(RwEngineInstance->curCamera));
        if ((dataFlags & rpPTANKDFLAGCNS2DROTATE) == rpPTANKDFLAGCNS2DROTATE) {
            sinRotate = sin(ptank->publicData.cRotate);
            cosRotate = cos(ptank->publicData.cRotate);
            negSin = -sinRotate;
            axes[0].x = cosRotate * ltm->right.x + negSin * ltm->up.x;
            axes[0].y = cosRotate * ltm->right.y + negSin * ltm->up.y;
            axes[0].z = cosRotate * ltm->right.z + negSin * ltm->up.z;
            axes[1].x = sinRotate * ltm->right.x + cosRotate * ltm->up.x;
            axes[1].y = sinRotate * ltm->right.y + cosRotate * ltm->up.y;
            axes[1].z = sinRotate * ltm->right.z + cosRotate * ltm->up.z;
        } else {
            axes[0] = ltm->right;
            axes[1] = ltm->up;
        }
    }
    axes[1].x = -1.0f * axes[1].x;
    axes[1].y = -1.0f * axes[1].y;
    axes[1].z = -1.0f * axes[1].z;
    ptank->publicData.userData = axes;

    if (ptank->publicData.vertexAlphaBlend) {
        RwRenderStateGet(rwRENDERSTATESRCBLEND, &srcBlend);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)ptank->publicData.srcBlend);
        RwRenderStateGet(rwRENDERSTATEDESTBLEND, &dstBlend);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)ptank->publicData.dstBlend);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
    } else {
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
    }

    ptank->defaultRenderCB(atomic);

    if (ptank->publicData.vertexAlphaBlend) {
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)srcBlend);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)dstBlend);
    }
    return FALSE;
}
