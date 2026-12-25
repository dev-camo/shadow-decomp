/* RenderWare cameras: their view matrices, frustum planes and corners, clip planes and depth
 * scale, and creating and destroying them. */
#include "rw/rwcore.h"
#include "layout_check.h"

/* The engine globals of the camera module */
typedef struct rwCameraGlobals {
    /* 0x0 */ RwFreeList *cameraFreeList;
} rwCameraGlobals;
CHECK_SIZEOF(rwCameraGlobals, 0x4);

#define RWCAMERAGLOBAL(var)                                                                        \
    (RWPLUGINOFFSET(rwCameraGlobals, RwEngineInstance, cameraModule.globalsOffset)->var)

/* Which of a box's two corners on each axis is closest to the plane: 0 when the normal's
 * component is negative, else 1 */
#define FRUSTUMPLANECLOSEST(component) ((RwUInt8)((((RwSplitBits *)&(component))->nInt >> 31) + 1))

/* Sets a frustum plane's closest corner flags from its normal */
#define FRUSTUMPLANESETCLOSEST(frustumPlane)                                                       \
    do {                                                                                           \
        (frustumPlane)->closestX = FRUSTUMPLANECLOSEST((frustumPlane)->plane.normal.x);            \
        (frustumPlane)->closestY = FRUSTUMPLANECLOSEST((frustumPlane)->plane.normal.y);            \
        (frustumPlane)->closestZ = FRUSTUMPLANECLOSEST((frustumPlane)->plane.normal.z);            \
    } while (0)

/* Sets a frustum plane's normal to the normalized cross product of two edges, its distance from
 * a point on it, and its closest corner flags */
#define FRUSTUMPLANEFROMEDGES(frustumPlane, edgeA, edgeB, point)                                   \
    do {                                                                                           \
        RwReal recip_;                                                                             \
                                                                                                   \
        (frustumPlane)->plane.normal.x = (edgeA).y * (edgeB).z - (edgeA).z * (edgeB).y;            \
        (frustumPlane)->plane.normal.y = (edgeA).z * (edgeB).x - (edgeA).x * (edgeB).z;            \
        (frustumPlane)->plane.normal.z = (edgeA).x * (edgeB).y - (edgeA).y * (edgeB).x;            \
        recip_ = _rwInvSqrt((frustumPlane)->plane.normal.x * (frustumPlane)->plane.normal.x +      \
                            (frustumPlane)->plane.normal.y * (frustumPlane)->plane.normal.y +      \
                            (frustumPlane)->plane.normal.z * (frustumPlane)->plane.normal.z);      \
        (frustumPlane)->plane.normal.x *= recip_;                                                  \
        (frustumPlane)->plane.normal.y *= recip_;                                                  \
        (frustumPlane)->plane.normal.z *= recip_;                                                  \
        (frustumPlane)->plane.distance = (point).x * (frustumPlane)->plane.normal.x +              \
                                         (point).y * (frustumPlane)->plane.normal.y +              \
                                         (point).z * (frustumPlane)->plane.normal.z;               \
        FRUSTUMPLANESETCLOSEST(frustumPlane);                                                      \
    } while (0)

/* Sets a frustum plane opposite another, through a point */
#define FRUSTUMPLANEOPPOSITE(frustumPlane, other, point)                                           \
    do {                                                                                           \
        (frustumPlane)->plane.normal.x = -(other)->plane.normal.x;                                 \
        (frustumPlane)->plane.normal.y = -(other)->plane.normal.y;                                 \
        (frustumPlane)->plane.normal.z = -(other)->plane.normal.z;                                 \
        (frustumPlane)->plane.distance = (point).x * (frustumPlane)->plane.normal.x +              \
                                         (point).y * (frustumPlane)->plane.normal.y +              \
                                         (point).z * (frustumPlane)->plane.normal.z;               \
        FRUSTUMPLANESETCLOSEST(frustumPlane);                                                      \
    } while (0)

/* The camera plugin registry */
RwPluginRegistry cameraTKList = {sizeof(RwCamera), sizeof(RwCamera), 0, 0, NULL, NULL};

static RwFreeList _rwCameraFreeList;

static RwInt32 _rwCameraFreeListBlockSize = 4;      /* cameras per free list block */
static RwInt32 _rwCameraFreeListPreallocBlocks = 1; /* free list blocks to preallocate */

static RwModuleInfo cameraModule;

/* Sets the depth scale and shift that map a camera's reciprocal depth (or depth, for a parallel
 * camera) into the device's depth range, just inside it */
static void CameraUpdateZShiftScale(RwCamera *camera) {
    RwReal zOutInf = RwEngineInstance->dOpenDevice.zBufferNear;
    RwReal zOutSup = RwEngineInstance->dOpenDevice.zBufferFar;
    RwReal zInInf;
    RwReal zInSup;
    RwReal zScale;
    RwReal zDelta;

    switch (camera->projectionType) {
    case rwPARALLEL:
        zInSup = camera->farPlane;
        zInInf = camera->nearPlane;
        break;
    case rwPERSPECTIVE:
    default:
        zInSup = 1.0f / camera->farPlane;
        zInInf = 1.0f / camera->nearPlane;
        break;
    }

    zDelta = 0.0001f * (zOutSup - zOutInf);
    zOutSup -= zDelta;
    zOutInf += zDelta;
    zScale = (zOutSup - zOutInf) / (zInSup - zInInf);
    camera->zScale = zScale;
    camera->zShift = 0.5f * ((zOutSup + zOutInf) - zScale * (zInSup + zInInf));
}

/* The perspective frustum's corners in the world, near then far, and its planes: far, near, then
 * the four sides */
static void CameraBuildPerspClipPlanes(RwCamera *camera) {
    RwV3d vTmp;
    RwV3d vTmp2;
    RwV3d vRight;
    RwV3d vUp;
    RwV3d vCOP;
    RwMatrix *cameraLTM = &RwCameraGetFrame(camera)->ltm;
    RwReal scale;
    RwInt32 i;
    RwV3d *frustumVerts = camera->frustumCorners;
    RwFrustumPlane *frustumPlanes = camera->frustumPlanes;

    /* The centre of projection relative to the camera: the view offset along right and up */
    scale = -camera->viewOffset.x;
    vCOP.x = cameraLTM->right.x * scale;
    vCOP.y = cameraLTM->right.y * scale;
    vCOP.z = cameraLTM->right.z * scale;
    vCOP.x += cameraLTM->up.x * camera->viewOffset.y;
    vCOP.y += cameraLTM->up.y * camera->viewOffset.y;
    vCOP.z += cameraLTM->up.z * camera->viewOffset.y;

    /* The corners of the view window, a unit along the view direction */
    vRight.x = cameraLTM->right.x * camera->viewWindow.x;
    vRight.y = cameraLTM->right.y * camera->viewWindow.x;
    vRight.z = cameraLTM->right.z * camera->viewWindow.x;
    vTmp.x = cameraLTM->at.x + vRight.x;
    vTmp.y = cameraLTM->at.y + vRight.y;
    vTmp.z = cameraLTM->at.z + vRight.z;

    vUp.x = cameraLTM->up.x * camera->viewWindow.y;
    vUp.y = cameraLTM->up.y * camera->viewWindow.y;
    vUp.z = cameraLTM->up.z * camera->viewWindow.y;
    vTmp.x += vUp.x;
    vTmp.y += vUp.y;
    vTmp.z += vUp.z;

    vRight.x = 2.0f * vRight.x;
    vRight.y = 2.0f * vRight.y;
    vRight.z = 2.0f * vRight.z;
    vUp.x = 2.0f * vUp.x;
    vUp.y = 2.0f * vUp.y;
    vUp.z = 2.0f * vUp.z;
    frustumVerts[0] = vTmp;
    vTmp.x -= vRight.x;
    vTmp.y -= vRight.y;
    vTmp.z -= vRight.z;
    frustumVerts[1] = vTmp;
    vTmp.x -= vUp.x;
    vTmp.y -= vUp.y;
    vTmp.z -= vUp.z;
    frustumVerts[2] = vTmp;
    vTmp.x += vRight.x;
    vTmp.y += vRight.y;
    vTmp.z += vRight.z;
    frustumVerts[3] = vTmp;

    /* Each corner at the near and far planes, from the centre of projection */
    for (i = 0; i < 4; i++) {
        RwV3d *target;

        target = &frustumVerts[i];
        vTmp.x = target->x - vCOP.x;
        vTmp.y = target->y - vCOP.y;
        vTmp.z = target->z - vCOP.z;
        target->x = vCOP.x + cameraLTM->pos.x;
        target->y = vCOP.y + cameraLTM->pos.y;
        target->z = vCOP.z + cameraLTM->pos.z;
        target->x += vTmp.x * camera->nearPlane;
        target->y += vTmp.y * camera->nearPlane;
        target->z += vTmp.z * camera->nearPlane;

        target = &frustumVerts[4 + i];
        target->x = vCOP.x + cameraLTM->pos.x;
        target->y = vCOP.y + cameraLTM->pos.y;
        target->z = vCOP.z + cameraLTM->pos.z;
        target->x += vTmp.x * camera->farPlane;
        target->y += vTmp.y * camera->farPlane;
        target->z += vTmp.z * camera->farPlane;
    }

    /* The far plane faces along the view, through the far corners */
    frustumPlanes[0].plane.normal = cameraLTM->at;
    frustumPlanes[0].plane.distance = frustumVerts[4].x * cameraLTM->at.x +
                                      frustumVerts[4].y * cameraLTM->at.y +
                                      frustumVerts[4].z * cameraLTM->at.z;
    FRUSTUMPLANESETCLOSEST(&frustumPlanes[0]);

    /* The near plane faces back, through the near corners */
    FRUSTUMPLANEOPPOSITE(&frustumPlanes[1], &frustumPlanes[0], frustumVerts[0]);

    /* The sides, through the corners about the far plane's second and fourth corners */
    vTmp.x = frustumVerts[1].x - frustumVerts[5].x;
    vTmp.y = frustumVerts[1].y - frustumVerts[5].y;
    vTmp.z = frustumVerts[1].z - frustumVerts[5].z;
    vTmp2.x = frustumVerts[6].x - frustumVerts[5].x;
    vTmp2.y = frustumVerts[6].y - frustumVerts[5].y;
    vTmp2.z = frustumVerts[6].z - frustumVerts[5].z;
    FRUSTUMPLANEFROMEDGES(&frustumPlanes[2], vTmp, vTmp2, frustumVerts[1]);
    vTmp2.x = frustumVerts[4].x - frustumVerts[5].x;
    vTmp2.y = frustumVerts[4].y - frustumVerts[5].y;
    vTmp2.z = frustumVerts[4].z - frustumVerts[5].z;
    FRUSTUMPLANEFROMEDGES(&frustumPlanes[3], vTmp2, vTmp, frustumVerts[1]);

    vTmp.x = frustumVerts[3].x - frustumVerts[7].x;
    vTmp.y = frustumVerts[3].y - frustumVerts[7].y;
    vTmp.z = frustumVerts[3].z - frustumVerts[7].z;
    vTmp2.x = frustumVerts[4].x - frustumVerts[7].x;
    vTmp2.y = frustumVerts[4].y - frustumVerts[7].y;
    vTmp2.z = frustumVerts[4].z - frustumVerts[7].z;
    FRUSTUMPLANEFROMEDGES(&frustumPlanes[4], vTmp, vTmp2, frustumVerts[3]);
    vTmp2.x = frustumVerts[6].x - frustumVerts[7].x;
    vTmp2.y = frustumVerts[6].y - frustumVerts[7].y;
    vTmp2.z = frustumVerts[6].z - frustumVerts[7].z;
    FRUSTUMPLANEFROMEDGES(&frustumPlanes[5], vTmp2, vTmp, frustumVerts[3]);
}

/* The perspective view matrix: from the world into the camera's view, with the view window and
 * offset mapped into [0, 1] */
static RwCamera *CameraBuildPerspViewMatrix(RwCamera *camera) {
    RwReal scale;
    RwV3d vVector;
    RwMatrix *cameraLTM = &RwCameraGetFrame(camera)->ltm;
    RwMatrix *viewMatrix = &camera->viewMatrix;

    scale = camera->recipViewWindow.x * -0.5f;
    vVector.x = cameraLTM->right.x * scale;
    vVector.y = cameraLTM->right.y * scale;
    vVector.z = cameraLTM->right.z * scale;
    /* scale now holds the shift along the view direction */
    scale = 0.5f - scale * camera->viewOffset.x;
    vVector.x += cameraLTM->at.x * scale;
    vVector.y += cameraLTM->at.y * scale;
    vVector.z += cameraLTM->at.z * scale;
    viewMatrix->right.x = vVector.x;
    viewMatrix->up.x = vVector.y;
    viewMatrix->at.x = vVector.z;
    viewMatrix->pos.x =
        0.5f - (scale + (cameraLTM->pos.x * vVector.x + cameraLTM->pos.y * vVector.y +
                         cameraLTM->pos.z * vVector.z));

    scale = camera->recipViewWindow.y * -0.5f;
    vVector.x = cameraLTM->up.x * scale;
    vVector.y = cameraLTM->up.y * scale;
    vVector.z = cameraLTM->up.z * scale;
    scale = 0.5f + scale * camera->viewOffset.y;
    vVector.x += cameraLTM->at.x * scale;
    vVector.y += cameraLTM->at.y * scale;
    vVector.z += cameraLTM->at.z * scale;
    viewMatrix->right.y = vVector.x;
    viewMatrix->up.y = vVector.y;
    viewMatrix->at.y = vVector.z;
    viewMatrix->pos.y =
        0.5f - (scale + (cameraLTM->pos.x * vVector.x + cameraLTM->pos.y * vVector.y +
                         cameraLTM->pos.z * vVector.z));

    viewMatrix->right.z = cameraLTM->at.x;
    viewMatrix->up.z = cameraLTM->at.y;
    viewMatrix->at.z = cameraLTM->at.z;
    viewMatrix->pos.z = -(cameraLTM->pos.x * cameraLTM->at.x + cameraLTM->pos.y * cameraLTM->at.y +
                          cameraLTM->pos.z * cameraLTM->at.z);

    RwMatrixOptimize(viewMatrix, NULL);
    return camera;
}

/* The parallel frustum's corners in the world, near then far, and its planes: far, near, then
 * the four sides */
static void CameraBuildParallelClipPlanes(RwCamera *camera) {
    RwReal width;
    RwReal height;
    RwReal nearPlane;
    RwReal farPlane;
    RwReal offsetx;
    RwReal offsety;
    RwReal offset;
    RwV3d vTmp;
    RwV3d vTmp2;
    RwV3d *frustumVerts = camera->frustumCorners;
    RwMatrix *cameraLTM = &RwCameraGetFrame(camera)->ltm;

    width = camera->viewWindow.x;
    height = camera->viewWindow.y;
    nearPlane = camera->nearPlane;
    farPlane = camera->farPlane;
    offsetx = -camera->viewOffset.x;
    offsety = camera->viewOffset.y;

    /* The view window's corners at the near and far planes, in the camera's space; the offset
     * shears them with the distance */
    frustumVerts[0].z = frustumVerts[1].z = frustumVerts[2].z = frustumVerts[3].z = nearPlane;
    frustumVerts[4].z = frustumVerts[5].z = frustumVerts[6].z = frustumVerts[7].z = farPlane;

    offset = (1.0f - nearPlane) * offsetx;
    frustumVerts[0].x = frustumVerts[3].x = width + offset;
    frustumVerts[1].x = frustumVerts[2].x = -width + offset;

    offset = (1.0f - farPlane) * offsetx;
    frustumVerts[4].x = frustumVerts[7].x = width + offset;
    frustumVerts[5].x = frustumVerts[6].x = -width + offset;

    offset = (1.0f - nearPlane) * offsety;
    frustumVerts[0].y = frustumVerts[1].y = height + offset;
    frustumVerts[2].y = frustumVerts[3].y = -height + offset;

    offset = (1.0f - farPlane) * offsety;
    frustumVerts[4].y = frustumVerts[5].y = height + offset;
    frustumVerts[6].y = frustumVerts[7].y = -height + offset;
    RwV3dTransformPoints(frustumVerts, frustumVerts, 8, cameraLTM);

    /* The far plane faces along the view, through the far corners */
    camera->frustumPlanes[0].plane.normal = cameraLTM->at;
    camera->frustumPlanes[0].plane.distance =
        frustumVerts[4].x * camera->frustumPlanes[0].plane.normal.x +
        frustumVerts[4].y * camera->frustumPlanes[0].plane.normal.y +
        frustumVerts[4].z * camera->frustumPlanes[0].plane.normal.z;
    FRUSTUMPLANESETCLOSEST(&camera->frustumPlanes[0]);

    /* The near plane faces back, through the near corners */
    FRUSTUMPLANEOPPOSITE(&camera->frustumPlanes[1], &camera->frustumPlanes[0], frustumVerts[0]);

    /* Two sides from the far plane's second corner, and the two opposite sides */
    vTmp.x = frustumVerts[1].x - frustumVerts[5].x;
    vTmp.y = frustumVerts[1].y - frustumVerts[5].y;
    vTmp.z = frustumVerts[1].z - frustumVerts[5].z;
    vTmp2.x = frustumVerts[6].x - frustumVerts[5].x;
    vTmp2.y = frustumVerts[6].y - frustumVerts[5].y;
    vTmp2.z = frustumVerts[6].z - frustumVerts[5].z;
    FRUSTUMPLANEFROMEDGES(&camera->frustumPlanes[2], vTmp, vTmp2, frustumVerts[1]);
    vTmp2.x = frustumVerts[4].x - frustumVerts[5].x;
    vTmp2.y = frustumVerts[4].y - frustumVerts[5].y;
    vTmp2.z = frustumVerts[4].z - frustumVerts[5].z;
    FRUSTUMPLANEFROMEDGES(&camera->frustumPlanes[3], vTmp2, vTmp, frustumVerts[1]);
    FRUSTUMPLANEOPPOSITE(&camera->frustumPlanes[4], &camera->frustumPlanes[2], frustumVerts[3]);
    FRUSTUMPLANEOPPOSITE(&camera->frustumPlanes[5], &camera->frustumPlanes[3], frustumVerts[3]);
}

/* The parallel view matrix: from the world into the camera's view, with the view window and
 * offset mapped into [0, 1] */
static RwCamera *CameraBuildParallelViewMatrix(RwCamera *camera) {
    RwReal scale;
    RwV3d vVector;
    RwMatrix *cameraLTM = &RwCameraGetFrame(camera)->ltm;
    RwMatrix *viewMatrix = &camera->viewMatrix;

    scale = camera->recipViewWindow.x * -0.5f;
    vVector.x = cameraLTM->right.x * scale;
    vVector.y = cameraLTM->right.y * scale;
    vVector.z = cameraLTM->right.z * scale;
    /* scale now holds the shift along the view direction */
    scale = -(scale * camera->viewOffset.x);
    vVector.x += cameraLTM->at.x * scale;
    vVector.y += cameraLTM->at.y * scale;
    vVector.z += cameraLTM->at.z * scale;
    viewMatrix->right.x = vVector.x;
    viewMatrix->up.x = vVector.y;
    viewMatrix->at.x = vVector.z;
    viewMatrix->pos.x =
        0.5f - (scale + (cameraLTM->pos.x * vVector.x + cameraLTM->pos.y * vVector.y +
                         cameraLTM->pos.z * vVector.z));

    scale = camera->recipViewWindow.y * -0.5f;
    vVector.x = cameraLTM->up.x * scale;
    vVector.y = cameraLTM->up.y * scale;
    vVector.z = cameraLTM->up.z * scale;
    scale = scale * camera->viewOffset.y;
    vVector.x += cameraLTM->at.x * scale;
    vVector.y += cameraLTM->at.y * scale;
    vVector.z += cameraLTM->at.z * scale;
    viewMatrix->right.y = vVector.x;
    viewMatrix->up.y = vVector.y;
    viewMatrix->at.y = vVector.z;
    viewMatrix->pos.y =
        0.5f - (scale + (cameraLTM->pos.x * vVector.x + cameraLTM->pos.y * vVector.y +
                         cameraLTM->pos.z * vVector.z));

    viewMatrix->right.z = cameraLTM->at.x;
    viewMatrix->up.z = cameraLTM->at.y;
    viewMatrix->at.z = cameraLTM->at.z;
    viewMatrix->pos.z = -(cameraLTM->pos.x * cameraLTM->at.x + cameraLTM->pos.y * cameraLTM->at.y +
                          cameraLTM->pos.z * cameraLTM->at.z);

    RwMatrixOptimize(viewMatrix, NULL);
    return camera;
}

/* Updates a camera when its frame moves: its view matrix, frustum and the frustum's bounding box */
static void *CameraSync(void *type) {
    RwCamera *camera = (RwCamera *)type;

    if (camera->projectionType == rwPERSPECTIVE) {
        CameraBuildPerspViewMatrix(camera);
        CameraBuildPerspClipPlanes(camera);
    } else {
        CameraBuildParallelViewMatrix(camera);
        CameraBuildParallelClipPlanes(camera);
    }
    RwBBoxCalculate(&camera->frustumBoundBox, camera->frustumCorners, 8);
    return type;
}

/* The default end of a camera update: the device's, after which no camera is current */
static RwCamera *CameraEndUpdate(RwCamera *camera) {
    if (RwEngineInstance->stdFunc[rwSTANDARDCAMERAENDUPDATE](NULL, camera, 0)) {
        RwEngineInstance->curCamera = NULL;
        return camera;
    }
    return NULL;
}

/* The default start of a camera update: the camera is current, dirty frames are synchronized,
 * then the device's */
static RwCamera *CameraBeginUpdate(RwCamera *camera) {
    RwEngineInstance->curCamera = camera;
    _rwFrameSyncDirty();
    if (RwEngineInstance->stdFunc[rwSTANDARDCAMERABEGINUPDATE](NULL, camera, 0)) {
        _rwPipeInitForCamera(camera);
        return camera;
    }
    return NULL;
}

void *_rwCameraClose(void *instance, RwInt32 offset, RwInt32 size) {
    if (RWCAMERAGLOBAL(cameraFreeList) != NULL) {
        RwFreeListDestroy(RWCAMERAGLOBAL(cameraFreeList));
        RWCAMERAGLOBAL(cameraFreeList) = NULL;
    }
    cameraModule.numInstances--;
    return instance;
}

/* Opens the camera module: its free list of cameras with their plugins' data */
void *_rwCameraOpen(void *instance, RwInt32 offset, RwInt32 size) {
    cameraModule.globalsOffset = offset;
    RWCAMERAGLOBAL(cameraFreeList) = RwFreeListCreateAndPreallocateSpace(
        cameraTKList.sizeOfStruct, _rwCameraFreeListBlockSize, 4, _rwCameraFreeListPreallocBlocks,
        &_rwCameraFreeList, rwMEMHINTDUR_GLOBAL | rwID_CAMERA);
    if (RWCAMERAGLOBAL(cameraFreeList) == NULL) {
        return NULL;
    }
    cameraModule.numInstances++;
    return instance;
}

RwCamera *RwCameraEndUpdate(RwCamera *camera) {
    return camera->endUpdate(camera);
}

RwCamera *RwCameraBeginUpdate(RwCamera *camera) {
    return camera->beginUpdate(camera);
}

RwCamera *RwCameraSetViewOffset(RwCamera *camera, const RwV2d *offset) {
    camera->viewOffset = *offset;
    if (RwCameraGetFrame(camera) != NULL) {
        RwFrameUpdateObjects(RwCameraGetFrame(camera));
    }
    return camera;
}

RwCamera *RwCameraSetNearClipPlane(RwCamera *camera, RwReal nearClip) {
    camera->nearPlane = nearClip;
    CameraUpdateZShiftScale(camera);
    if (RwCameraGetFrame(camera) != NULL) {
        RwFrameUpdateObjects(RwCameraGetFrame(camera));
    }
    return camera;
}

RwCamera *RwCameraSetFarClipPlane(RwCamera *camera, RwReal farClip) {
    camera->farPlane = farClip;
    CameraUpdateZShiftScale(camera);
    if (RwCameraGetFrame(camera) != NULL) {
        RwFrameUpdateObjects(RwCameraGetFrame(camera));
    }
    return camera;
}

/* Whether a sphere is outside, crossing or inside a camera's frustum */
RwFrustumTestResult RwCameraFrustumTestSphere(const RwCamera *camera, const RwSphere *sphere) {
    const RwFrustumPlane *frustumPlane = camera->frustumPlanes;
    RwInt32 numPlanes = 6;
    RwFrustumTestResult result = rwSPHEREINSIDE;

    while (numPlanes--) {
        RwReal nDot;

        nDot = sphere->center.x * frustumPlane->plane.normal.x +
               sphere->center.y * frustumPlane->plane.normal.y +
               sphere->center.z * frustumPlane->plane.normal.z;
        nDot -= frustumPlane->plane.distance;

        if (nDot > sphere->radius) {
            return rwSPHEREOUTSIDE;
        }
        if (nDot > -sphere->radius) {
            result = rwSPHEREBOUNDARY;
        }
        frustumPlane++;
    }
    return result;
}

/* Clears a camera's rasters with the device */
RwCamera *RwCameraClear(RwCamera *camera, RwRGBA *color, RwInt32 clearMode) {
    if (RwEngineInstance->stdFunc[rwSTANDARDCAMERACLEAR](camera, color, clearMode)) {
        return camera;
    }
    return NULL;
}

/* Shows a camera's frame buffer */
RwCamera *RwCameraShowRaster(RwCamera *camera, void *dev, RwUInt32 flags) {
    if (RwRasterShowRaster(camera->frameBuffer, dev, flags)) {
        return camera;
    }
    return NULL;
}

RwCamera *RwCameraSetProjection(RwCamera *camera, RwCameraProjection projection) {
    switch (projection) {
    case rwPERSPECTIVE:
    case rwPARALLEL:
        camera->projectionType = projection;
        if (RwCameraGetFrame(camera) != NULL) {
            RwFrameUpdateObjects(RwCameraGetFrame(camera));
        }
        CameraUpdateZShiftScale(camera);
        return camera;
    default:
        RWERRORCORE((E_RW_BADPARAM, "Invalid projection type specified"));
        return NULL;
    }
}

RwCamera *RwCameraSetViewWindow(RwCamera *camera, const RwV2d *viewWindow) {
    camera->viewWindow = *viewWindow;
    camera->recipViewWindow.x = 1.0f / camera->viewWindow.x;
    camera->recipViewWindow.y = 1.0f / camera->viewWindow.y;
    if (RwCameraGetFrame(camera) != NULL) {
        RwFrameUpdateObjects(RwCameraGetFrame(camera));
    }
    return camera;
}

RwInt32 RwCameraRegisterPlugin(RwInt32 size, RwUInt32 pluginID,
                               RwPluginObjectConstructor constructCB,
                               RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB) {
    return _rwPluginRegistryAddPlugin(&cameraTKList, size, pluginID, constructCB, destructCB,
                                      copyCB);
}

RwBool RwCameraDestroy(RwCamera *camera) {
    _rwPluginRegistryDeInitObject(&cameraTKList, camera);
    _rwObjectHasFrameReleaseFrame(camera);
    RwFreeListFree(RWCAMERAGLOBAL(cameraFreeList), camera);
    return TRUE;
}

/* Creates a perspective camera with a unit view window, no offset or rasters, and default planes */
RwCamera *RwCameraCreate(void) {
    RwCamera *camera =
        RwFreeListAlloc(RWCAMERAGLOBAL(cameraFreeList), rwMEMHINTDUR_EVENT | rwID_CAMERA);

    if (camera == NULL) {
        return NULL;
    }
    RWOBJECTINITIALIZE(&camera->object.object, rwCAMERA, 0);
    camera->object.sync = CameraSync;
    camera->beginUpdate = CameraBeginUpdate;
    camera->endUpdate = CameraEndUpdate;
    camera->viewWindow.y = 1.0f;
    camera->viewWindow.x = 1.0f;
    camera->recipViewWindow.y = 1.0f;
    camera->recipViewWindow.x = 1.0f;
    camera->viewOffset.y = 0.0f;
    camera->viewOffset.x = 0.0f;
    camera->nearPlane = 0.05f;
    camera->farPlane = 10.0f;
    camera->fogPlane = 5.0f;
    camera->frameBuffer = NULL;
    camera->zBuffer = NULL;
    camera->projectionType = rwPERSPECTIVE;
    CameraUpdateZShiftScale(camera);
    camera->viewMatrix.flags = 0;
    _rwPluginRegistryInitObject(&cameraTKList, camera);
    return camera;
}
