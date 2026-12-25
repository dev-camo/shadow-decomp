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
    RpPTankAtomicExtPrv *pTankPrvData = PTANKEXT(atomic);
    RwInt32 renderFlags = 0;

    pTankPrvData->insSetupCB = NULL;
    pTankPrvData->insPosCB = NULL;
    pTankPrvData->insUVCB = NULL;
    pTankPrvData->insColorsCB = NULL;
    pTankPrvData->insNormalsCB = NULL;
    pTankPrvData->insEndingCB = NULL;

    if (pTankPrvData->publicData.format.dataFlags & rpPTANKDFLAGMATRIX) {
        if (pTankPrvData->publicData.format.dataFlags & rpPTANKDFLAGUSECENTER) {
            pTankPrvData->insPosCB = (PTankInsPosCallBack)_rpPTankGameCubeAsmVtxRender_CC_PPM;
            renderFlags |= PTANKPLATFLAGKERNELMATRIXCENTER;
        } else {
            pTankPrvData->insPosCB = (PTankInsPosCallBack)_rpPTankGameCubeAsmVtxRender_NC_PPM;
            renderFlags |= PTANKPLATFLAGKERNELMATRIX;
        }
    } else if (pTankPrvData->publicData.format.dataFlags & rpPTANKDFLAGCNSMATRIX) {
        if (pTankPrvData->publicData.format.dataFlags & rpPTANKDFLAGUSECENTER) {
            pTankPrvData->insPosCB = (PTankInsPosCallBack)_rpPTankGameCubeAsmVtxRender_CC_CS_NR;
            renderFlags |= PTANKPLATFLAGKERNELBASICCENTER;
        } else {
            pTankPrvData->insPosCB = (PTankInsPosCallBack)_rpPTankGameCubeAsmVtxRender_NC_CS_NR;
            renderFlags |= PTANKPLATFLAGKERNELBASIC;
        }
    } else if (pTankPrvData->publicData.format.dataFlags & rpPTANKDFLAG2DROTATE) {
        if (pTankPrvData->publicData.format.dataFlags & rpPTANKDFLAGSIZE) {
            if (pTankPrvData->publicData.format.dataFlags & rpPTANKDFLAGUSECENTER) {
                pTankPrvData->insPosCB =
                    (PTankInsPosCallBack)_rpPTankGameCubeAsmVtxRender_CC_PPS_PPR;
                renderFlags |= PTANKPLATFLAGKERNELROTATESIZECENTER;
            } else {
                pTankPrvData->insPosCB =
                    (PTankInsPosCallBack)_rpPTankGameCubeAsmVtxRender_NC_PPS_PPR;
                renderFlags |= PTANKPLATFLAGKERNELROTATESIZE;
            }
        } else {
            if (pTankPrvData->publicData.format.dataFlags & rpPTANKDFLAGUSECENTER) {
                pTankPrvData->insPosCB =
                    (PTankInsPosCallBack)_rpPTankGameCubeAsmVtxRender_CC_CS_PPR;
                renderFlags |= PTANKPLATFLAGKERNELROTATECENTER;
            } else {
                pTankPrvData->insPosCB =
                    (PTankInsPosCallBack)_rpPTankGameCubeAsmVtxRender_NC_CS_PPR;
                renderFlags |= PTANKPLATFLAGKERNELROTATE;
            }
        }
    } else if (pTankPrvData->publicData.format.dataFlags & rpPTANKDFLAGSIZE) {
        if (pTankPrvData->publicData.format.dataFlags & rpPTANKDFLAGUSECENTER) {
            pTankPrvData->insPosCB = (PTankInsPosCallBack)_rpPTankGameCubeAsmVtxRender_CC_PPS_NR;
            renderFlags |= PTANKPLATFLAGKERNELSIZECENTER;
        } else {
            pTankPrvData->insPosCB = (PTankInsPosCallBack)_rpPTankGameCubeAsmVtxRender_NC_PPS_NR;
            renderFlags |= PTANKPLATFLAGKERNELSIZE;
        }
    } else {
        if (pTankPrvData->publicData.format.dataFlags & rpPTANKDFLAGUSECENTER) {
            pTankPrvData->insPosCB = (PTankInsPosCallBack)_rpPTankGameCubeAsmVtxRender_CC_CS_NR;
            renderFlags |= PTANKPLATFLAGKERNELBASICCENTER;
        } else {
            pTankPrvData->insPosCB = (PTankInsPosCallBack)_rpPTankGameCubeAsmVtxRender_NC_CS_NR;
            renderFlags |= PTANKPLATFLAGKERNELBASIC;
        }
    }

    if (pTankPrvData->publicData.format.dataFlags & rpPTANKDFLAGVTX2TEXCOORDS) {
        renderFlags |= PTANKPLATFLAGVTX2TEXCOORDS;
    } else if (pTankPrvData->publicData.format.dataFlags & rpPTANKDFLAGVTX4TEXCOORDS) {
        renderFlags |= PTANKPLATFLAGVTX4TEXCOORDS;
    } else if (pTankPrvData->publicData.format.dataFlags & rpPTANKDFLAGCNSVTX2TEXCOORDS) {
        renderFlags |= PTANKPLATFLAGCNSVTX2TEXCOORDS;
    } else if (pTankPrvData->publicData.format.dataFlags & rpPTANKDFLAGCNSVTX4TEXCOORDS) {
        renderFlags |= PTANKPLATFLAGCNSVTX4TEXCOORDS;
    }

    if (pTankPrvData->publicData.format.dataFlags & rpPTANKDFLAGCOLOR) {
        renderFlags |= PTANKPLATFLAGCOLOR;
    } else if (pTankPrvData->publicData.format.dataFlags & rpPTANKDFLAGVTXCOLOR) {
        renderFlags |= PTANKPLATFLAGVTXCOLOR;
    } else if (pTankPrvData->publicData.format.dataFlags & rpPTANKDFLAGCNSVTXCOLOR) {
        renderFlags |= PTANKPLATFLAGCNSVTXCOLOR;
    } else {
        renderFlags |= PTANKPLATFLAGCNSCOLOR;
    }

    if (pTankPrvData->publicData.format.dataFlags & rpPTANKDFLAGNORMAL) {
        renderFlags |= PTANKPLATFLAGNORMAL;
    }
    pTankPrvData->platFlags = renderFlags;
}

/* The default create callback: a one-vertex geometry with one material and one empty mesh, in the
 * tank pipeline */
RwBool _rpPTankGameCubeCreateCallBack(RpAtomic *atomic, RpPTankData *pTankData, RwInt32 maxPCount,
                                      RwUInt32 dataFlags, RwUInt32 platFlags) {
    RpGeometry *geometry;
    RwUInt32 geometryFlag;
    RpMaterial *material;
    RwSurfaceProperties surfProp;
    RpTriangle triangle;
    RpMeshHeader *meshHeader;
    RpMesh *mesh;
    RwUInt32 size;
    RpGameCubeVtxFmt *fmt;

    fmt = RpGameCubeVtxFmtCreate();
    geometryFlag = rpGEOMETRYPOSITIONS;
    RpGameCubeVtxFmtSetPosition(fmt, rpF32, 0);
    if ((dataFlags & rpPTANKDFLAGNORMAL) == rpPTANKDFLAGNORMAL) {
        geometryFlag |= rpGEOMETRYNORMALS | rpGEOMETRYLIGHT;
        RpGameCubeVtxFmtSetNormal(fmt, rpF32, 0);
    }
    if (dataFlags & (rpPTANKDFLAGCOLOR | rpPTANKDFLAGVTXCOLOR | rpPTANKDFLAGCNSVTXCOLOR)) {
        geometryFlag |= rpGEOMETRYPRELIT;
        RpGameCubeVtxFmtSetPreLight(fmt, rpRGBA8);
    }
    if (dataFlags & (rpPTANKDFLAGVTX2TEXCOORDS | rpPTANKDFLAGVTX4TEXCOORDS |
                     rpPTANKDFLAGCNSVTX2TEXCOORDS | rpPTANKDFLAGCNSVTX4TEXCOORDS)) {
        geometryFlag |= rpGEOMETRYTEXTURED;
        RpGameCubeVtxFmtSetTexCoord(fmt, rwTEXTURECOORDINATEINDEX0, rpF32, 0);
    }

    geometry = RpGeometryCreateSpace(1.0f);
    geometry->flags = geometryFlag;
    geometry->numVertices = 1;
    RpGameCubeGeometrySetVtxFmt(geometry, fmt);
    RpGameCubeVtxFmtDestroy(fmt);

    material = RpMaterialCreate();
    surfProp.ambient = 0.3f;
    surfProp.specular = 1.0f;
    surfProp.diffuse = 1.0f;
    material->surfaceProps = surfProp;
    /* (sic) triangle is an uninitialised scratch value: the call is made for its side effect of
     * adding the material to the geometry's material list, and the material index it writes into
     * the triangle is not used */
    RpGeometryTriangleSetMaterial(geometry, &triangle, material);

    size = sizeof(RpMeshHeader) + sizeof(RpMesh);
    meshHeader = _rpMeshHeaderCreate(size);
    memset(meshHeader, 0, size);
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
RwBool _rpPTankGameCubeInstanceCallBack(RpAtomic *atomic, RpPTankData *pTankData, RwInt32 actPCount,
                                        RwUInt32 instFlags) {
    return TRUE;
}

/* The default render callback: renders the tank facing the current camera with the tank's blend
 * states */
RwBool _rpPTankGameCubeRenderCallBack(RpAtomic *atomic, RpPTankData *pTankData, RwInt32 actPCount) {
    RpPTankAtomicExtPrv *pTankPrvData = PTANKEXT(atomic);
    PTankRenderData renderData;
    RwBlendFunction srcBlend;
    RwBlendFunction dstBlend;
    RwV3d *right;
    RwV3d *up;
    RwInt32 format = pTankPrvData->publicData.format.dataFlags;

    if ((format & rpPTANKDFLAGCNSMATRIX) == rpPTANKDFLAGCNSMATRIX) {
        renderData.invRight = pTankPrvData->publicData.cMatrix.right;
        renderData.invUp = pTankPrvData->publicData.cMatrix.up;
    } else {
        RwMatrix *camLTM = RwFrameGetLTM(RwCameraGetFrame(RwEngineInstance->curCamera));

        right = &camLTM->right;
        up = &camLTM->up;
        if ((format & rpPTANKDFLAGCNS2DROTATE) == rpPTANKDFLAGCNS2DROTATE) {
            RwReal sinA = sin(pTankPrvData->publicData.cRotate);
            RwReal cosA = cos(pTankPrvData->publicData.cRotate);
            /* Matching workaround: the debug build has no variable for the negated sine. Written
             * into the products, it exchanges the registers of cosA and the negated sine (11 words
             * in the closest of the forms tried, among them 64 orders of the operands and the
             * library's vector macros). Revisit if a form without it gives the original code. */
            RwReal negSin = -sinA;

            renderData.invRight.x = cosA * right->x + negSin * up->x;
            renderData.invRight.y = cosA * right->y + negSin * up->y;
            renderData.invRight.z = cosA * right->z + negSin * up->z;
            renderData.invUp.x = sinA * right->x + cosA * up->x;
            renderData.invUp.y = sinA * right->y + cosA * up->y;
            renderData.invUp.z = sinA * right->z + cosA * up->z;
        } else {
            renderData.invRight = *right;
            renderData.invUp = *up;
        }
    }
    RwV3dScale(&renderData.invUp, &renderData.invUp, -1.0f);
    pTankPrvData->publicData.userData = &renderData;

    if (pTankPrvData->publicData.vertexAlphaBlend) {
        RwRenderStateGet(rwRENDERSTATESRCBLEND, &srcBlend);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)pTankPrvData->publicData.srcBlend);
        RwRenderStateGet(rwRENDERSTATEDESTBLEND, &dstBlend);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)pTankPrvData->publicData.dstBlend);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
    } else {
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
    }

    pTankPrvData->defaultRenderCB(atomic);

    if (pTankPrvData->publicData.vertexAlphaBlend) {
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)srcBlend);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)dstBlend);
    }
    return FALSE;
}
