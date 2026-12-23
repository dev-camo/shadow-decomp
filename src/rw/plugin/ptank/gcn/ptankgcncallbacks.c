/* RenderWare particle tank plugin (plugin ID 0x12F), GameCube: the choice of particle kernel, and
 * the default create, instance and render callbacks. */
#include "rw/rpptank.h"
#include <math.h>
#include <string.h>

/* The default callbacks */
RpPTankCallBacks lbl_8056D6F8 = {NULL, fn_80448850, fn_80448A1C, fn_80448A24};

/* Chooses the particle kernel and the platform flags for the tank's data flags */
static void fn_80448658(RpAtomic *atomic) {
    RpPTankAtomicExtPrv *ptank = PTANKEXT(atomic);
    RwUInt32 platFlags = 0;

    ptank->field_0x24 = 0;
    ptank->kernel = NULL;
    ptank->field_0x2C = 0;
    ptank->field_0x30 = 0;
    ptank->field_0x34 = 0;
    ptank->field_0x38 = 0;

    if (ptank->format.dataFlags & rpPTANKDFLAGMATRIX) {
        if (ptank->format.dataFlags & rpPTANKDFLAGUSECENTER) {
            ptank->kernel = fn_804495D0;
            platFlags |= PTANKPLATFLAGKERNELMATRIXCENTER;
        } else {
            ptank->kernel = fn_8044920C;
            platFlags |= PTANKPLATFLAGKERNELMATRIX;
        }
    } else if (ptank->format.dataFlags & rpPTANKDFLAGCNSMATRIX) {
        if (ptank->format.dataFlags & rpPTANKDFLAGUSECENTER) {
            ptank->kernel = fn_80449D5C;
            platFlags |= PTANKPLATFLAGKERNELBASICCENTER;
        } else {
            ptank->kernel = fn_80449994;
            platFlags |= PTANKPLATFLAGKERNELBASIC;
        }
    } else if (ptank->format.dataFlags & rpPTANKDFLAG2DROTATE) {
        if (ptank->format.dataFlags & rpPTANKDFLAGSIZE) {
            if (ptank->format.dataFlags & rpPTANKDFLAGUSECENTER) {
                ptank->kernel = fn_8044B654;
                platFlags |= PTANKPLATFLAGKERNELROTATESIZECENTER;
            } else {
                ptank->kernel = fn_8044B210;
                platFlags |= PTANKPLATFLAGKERNELROTATESIZE;
            }
        } else {
            if (ptank->format.dataFlags & rpPTANKDFLAGUSECENTER) {
                ptank->kernel = fn_8044ADA8;
                platFlags |= PTANKPLATFLAGKERNELROTATECENTER;
            } else {
                ptank->kernel = fn_8044A93C;
                platFlags |= PTANKPLATFLAGKERNELROTATE;
            }
        }
    } else if (ptank->format.dataFlags & rpPTANKDFLAGSIZE) {
        if (ptank->format.dataFlags & rpPTANKDFLAGUSECENTER) {
            ptank->kernel = fn_8044A540;
            platFlags |= PTANKPLATFLAGKERNELSIZECENTER;
        } else {
            ptank->kernel = fn_8044A168;
            platFlags |= PTANKPLATFLAGKERNELSIZE;
        }
    } else {
        if (ptank->format.dataFlags & rpPTANKDFLAGUSECENTER) {
            ptank->kernel = fn_80449D5C;
            platFlags |= PTANKPLATFLAGKERNELBASICCENTER;
        } else {
            ptank->kernel = fn_80449994;
            platFlags |= PTANKPLATFLAGKERNELBASIC;
        }
    }

    if (ptank->format.dataFlags & rpPTANKDFLAGVTX2TEXCOORDS) {
        platFlags |= PTANKPLATFLAGVTX2TEXCOORDS;
    } else if (ptank->format.dataFlags & rpPTANKDFLAGVTX4TEXCOORDS) {
        platFlags |= PTANKPLATFLAGVTX4TEXCOORDS;
    } else if (ptank->format.dataFlags & rpPTANKDFLAGCNSVTX2TEXCOORDS) {
        platFlags |= PTANKPLATFLAGCNSVTX2TEXCOORDS;
    } else if (ptank->format.dataFlags & rpPTANKDFLAGCNSVTX4TEXCOORDS) {
        platFlags |= PTANKPLATFLAGCNSVTX4TEXCOORDS;
    }

    if (ptank->format.dataFlags & rpPTANKDFLAGCOLOR) {
        platFlags |= PTANKPLATFLAGCOLOR;
    } else if (ptank->format.dataFlags & rpPTANKDFLAGVTXCOLOR) {
        platFlags |= PTANKPLATFLAGVTXCOLOR;
    } else if (ptank->format.dataFlags & rpPTANKDFLAGCNSVTXCOLOR) {
        platFlags |= PTANKPLATFLAGCNSVTXCOLOR;
    } else {
        platFlags |= PTANKPLATFLAGCNSCOLOR;
    }

    if (ptank->format.dataFlags & rpPTANKDFLAGNORMAL) {
        platFlags |= PTANKPLATFLAGNORMAL;
    }
    ptank->platFlags = platFlags;
}

/* The default create callback: a one-vertex geometry with one material and one empty mesh, in the
 * tank pipeline */
RwBool fn_80448850(RpAtomic *atomic, RpPTankData *ptankGlobal, RwInt32 maxPCount,
                   RwUInt32 dataFlags, RwUInt32 platFlags) {
    RpGeometry *geometry;
    RwUInt32 geometryFlags;
    RpGameCubeVertexFormat *format;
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
    fn_80448658(atomic);
    atomic->pipeline = lbl_805F1450;
    return TRUE;
}

/* The default instance callback: the kernels read the streams while rendering */
RwBool fn_80448A1C(RpAtomic *atomic, RpPTankData *ptankGlobal, RwInt32 actPCount,
                   RwUInt32 instFlags) {
    return TRUE;
}

/* The default render callback: renders the tank facing the current camera with the tank's blend
 * states */
RwBool fn_80448A24(RpAtomic *atomic, RpPTankData *ptankGlobal, RwInt32 actPCount) {
    RpPTankAtomicExtPrv *ptank = PTANKEXT(atomic);
    RwInt32 dataFlags = ptank->format.dataFlags;
    RwV3d axes[2];
    RwMatrix *ltm;
    RwReal sinRotate;
    RwReal cosRotate;
    RwReal negSin;
    RwInt32 srcBlend;
    RwInt32 dstBlend;

    if ((dataFlags & rpPTANKDFLAGCNSMATRIX) == rpPTANKDFLAGCNSMATRIX) {
        axes[0] = ptank->cMatrix.right;
        axes[1] = ptank->cMatrix.up;
    } else {
        ltm = RwFrameGetLTM(RwEngineInstance->curCamera->object.parent);
        if ((dataFlags & rpPTANKDFLAGCNS2DROTATE) == rpPTANKDFLAGCNS2DROTATE) {
            sinRotate = sin(ptank->cRotate);
            cosRotate = cos(ptank->cRotate);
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
    ptank->publicData.cameraAxes = axes;

    if (ptank->vertexAlphaBlend) {
        RwRenderStateGet(rwRENDERSTATESRCBLEND, &srcBlend);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)ptank->srcBlend);
        RwRenderStateGet(rwRENDERSTATEDESTBLEND, &dstBlend);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)ptank->dstBlend);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
    } else {
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
    }

    ptank->defaultRenderCB(atomic);

    if (ptank->vertexAlphaBlend) {
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)srcBlend);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)dstBlend);
    }
    return FALSE;
}
