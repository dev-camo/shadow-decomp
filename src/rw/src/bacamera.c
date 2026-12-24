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

/* The frame a camera is attached to */
#define CAMERAFRAME(camera) ((RwFrame *)(camera)->object.parent)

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
    RwReal zBufferNear = RwEngineInstance->dOpenDevice.zBufferNear;
    RwReal zBufferFar = RwEngineInstance->dOpenDevice.zBufferFar;
    RwReal nearDepth;
    RwReal farDepth;
    RwReal inset;
    RwReal zScale;

    switch (camera->projectionType) {
    case rwPARALLEL:
        farDepth = camera->farPlane;
        nearDepth = camera->nearPlane;
        break;
    case rwPERSPECTIVE:
    default:
        farDepth = 1.0f / camera->farPlane;
        nearDepth = 1.0f / camera->nearPlane;
        break;
    }

    inset = 0.0001f * (zBufferFar - zBufferNear);
    zBufferFar -= inset;
    zBufferNear += inset;
    zScale = (zBufferFar - zBufferNear) / (farDepth - nearDepth);
    camera->zScale = zScale;
    camera->zShift = 0.5f * ((zBufferFar + zBufferNear) - zScale * (farDepth + nearDepth));
}

/* The perspective frustum's corners in the world, near then far, and its planes: far, near, then
 * the four sides */
static void CameraBuildPerspClipPlanes(RwCamera *camera) {
    RwV3d temp;
    RwV3d edge;
    RwV3d right;
    RwV3d up;
    RwV3d centre;
    RwMatrix *ltm = &CAMERAFRAME(camera)->ltm;
    RwReal scale;
    RwInt32 i;
    RwV3d *corners = camera->frustumCorners;
    RwFrustumPlane *frustumPlanes = camera->frustumPlanes;

    /* The centre of projection relative to the camera: the view offset along right and up */
    scale = -camera->viewOffset.x;
    centre.x = ltm->right.x * scale;
    centre.y = ltm->right.y * scale;
    centre.z = ltm->right.z * scale;
    centre.x += ltm->up.x * camera->viewOffset.y;
    centre.y += ltm->up.y * camera->viewOffset.y;
    centre.z += ltm->up.z * camera->viewOffset.y;

    /* The corners of the view window, a unit along the view direction */
    right.x = ltm->right.x * camera->viewWindow.x;
    right.y = ltm->right.y * camera->viewWindow.x;
    right.z = ltm->right.z * camera->viewWindow.x;
    temp.x = ltm->at.x + right.x;
    temp.y = ltm->at.y + right.y;
    temp.z = ltm->at.z + right.z;

    up.x = ltm->up.x * camera->viewWindow.y;
    up.y = ltm->up.y * camera->viewWindow.y;
    up.z = ltm->up.z * camera->viewWindow.y;
    temp.x += up.x;
    temp.y += up.y;
    temp.z += up.z;

    right.x = 2.0f * right.x;
    right.y = 2.0f * right.y;
    right.z = 2.0f * right.z;
    up.x = 2.0f * up.x;
    up.y = 2.0f * up.y;
    up.z = 2.0f * up.z;
    corners[0] = temp;
    temp.x -= right.x;
    temp.y -= right.y;
    temp.z -= right.z;
    corners[1] = temp;
    temp.x -= up.x;
    temp.y -= up.y;
    temp.z -= up.z;
    corners[2] = temp;
    temp.x += right.x;
    temp.y += right.y;
    temp.z += right.z;
    corners[3] = temp;

    /* Each corner at the near and far planes, from the centre of projection */
    for (i = 0; i < 4; i++) {
        RwV3d *target;

        target = &corners[i];
        temp.x = target->x - centre.x;
        temp.y = target->y - centre.y;
        temp.z = target->z - centre.z;
        target->x = centre.x + ltm->pos.x;
        target->y = centre.y + ltm->pos.y;
        target->z = centre.z + ltm->pos.z;
        target->x += temp.x * camera->nearPlane;
        target->y += temp.y * camera->nearPlane;
        target->z += temp.z * camera->nearPlane;

        target = &corners[4 + i];
        target->x = centre.x + ltm->pos.x;
        target->y = centre.y + ltm->pos.y;
        target->z = centre.z + ltm->pos.z;
        target->x += temp.x * camera->farPlane;
        target->y += temp.y * camera->farPlane;
        target->z += temp.z * camera->farPlane;
    }

    /* The far plane faces along the view, through the far corners */
    frustumPlanes[0].plane.normal = ltm->at;
    frustumPlanes[0].plane.distance =
        corners[4].x * ltm->at.x + corners[4].y * ltm->at.y + corners[4].z * ltm->at.z;
    FRUSTUMPLANESETCLOSEST(&frustumPlanes[0]);

    /* The near plane faces back, through the near corners */
    FRUSTUMPLANEOPPOSITE(&frustumPlanes[1], &frustumPlanes[0], corners[0]);

    /* The sides, through the corners about the far plane's second and fourth corners */
    temp.x = corners[1].x - corners[5].x;
    temp.y = corners[1].y - corners[5].y;
    temp.z = corners[1].z - corners[5].z;
    edge.x = corners[6].x - corners[5].x;
    edge.y = corners[6].y - corners[5].y;
    edge.z = corners[6].z - corners[5].z;
    FRUSTUMPLANEFROMEDGES(&frustumPlanes[2], temp, edge, corners[1]);
    edge.x = corners[4].x - corners[5].x;
    edge.y = corners[4].y - corners[5].y;
    edge.z = corners[4].z - corners[5].z;
    FRUSTUMPLANEFROMEDGES(&frustumPlanes[3], edge, temp, corners[1]);

    temp.x = corners[3].x - corners[7].x;
    temp.y = corners[3].y - corners[7].y;
    temp.z = corners[3].z - corners[7].z;
    edge.x = corners[4].x - corners[7].x;
    edge.y = corners[4].y - corners[7].y;
    edge.z = corners[4].z - corners[7].z;
    FRUSTUMPLANEFROMEDGES(&frustumPlanes[4], temp, edge, corners[3]);
    edge.x = corners[6].x - corners[7].x;
    edge.y = corners[6].y - corners[7].y;
    edge.z = corners[6].z - corners[7].z;
    FRUSTUMPLANEFROMEDGES(&frustumPlanes[5], edge, temp, corners[3]);
}

/* The perspective view matrix: from the world into the camera's view, with the view window and
 * offset mapped into [0, 1] */
static RwCamera *CameraBuildPerspViewMatrix(RwCamera *camera) {
    RwReal scale;
    RwV3d row;
    RwMatrix *ltm = &CAMERAFRAME(camera)->ltm;
    RwMatrix *viewMatrix = &camera->viewMatrix;

    scale = camera->recipViewWindow.x * -0.5f;
    row.x = ltm->right.x * scale;
    row.y = ltm->right.y * scale;
    row.z = ltm->right.z * scale;
    /* scale now holds the shift along the view direction */
    scale = 0.5f - scale * camera->viewOffset.x;
    row.x += ltm->at.x * scale;
    row.y += ltm->at.y * scale;
    row.z += ltm->at.z * scale;
    viewMatrix->right.x = row.x;
    viewMatrix->up.x = row.y;
    viewMatrix->at.x = row.z;
    viewMatrix->pos.x =
        0.5f - (scale + (ltm->pos.x * row.x + ltm->pos.y * row.y + ltm->pos.z * row.z));

    scale = camera->recipViewWindow.y * -0.5f;
    row.x = ltm->up.x * scale;
    row.y = ltm->up.y * scale;
    row.z = ltm->up.z * scale;
    scale = 0.5f + scale * camera->viewOffset.y;
    row.x += ltm->at.x * scale;
    row.y += ltm->at.y * scale;
    row.z += ltm->at.z * scale;
    viewMatrix->right.y = row.x;
    viewMatrix->up.y = row.y;
    viewMatrix->at.y = row.z;
    viewMatrix->pos.y =
        0.5f - (scale + (ltm->pos.x * row.x + ltm->pos.y * row.y + ltm->pos.z * row.z));

    viewMatrix->right.z = ltm->at.x;
    viewMatrix->up.z = ltm->at.y;
    viewMatrix->at.z = ltm->at.z;
    viewMatrix->pos.z = -(ltm->pos.x * ltm->at.x + ltm->pos.y * ltm->at.y + ltm->pos.z * ltm->at.z);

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
    RwReal offsetX;
    RwReal offsetY;
    RwReal offset;
    RwV3d edgeA;
    RwV3d edgeB;
    RwV3d *corners = camera->frustumCorners;
    RwMatrix *ltm = &CAMERAFRAME(camera)->ltm;

    width = camera->viewWindow.x;
    height = camera->viewWindow.y;
    nearPlane = camera->nearPlane;
    farPlane = camera->farPlane;
    offsetX = -camera->viewOffset.x;
    offsetY = camera->viewOffset.y;

    /* The view window's corners at the near and far planes, in the camera's space; the offset
     * shears them with the distance */
    corners[0].z = corners[1].z = corners[2].z = corners[3].z = nearPlane;
    corners[4].z = corners[5].z = corners[6].z = corners[7].z = farPlane;

    offset = (1.0f - nearPlane) * offsetX;
    corners[0].x = corners[3].x = width + offset;
    corners[1].x = corners[2].x = -width + offset;

    offset = (1.0f - farPlane) * offsetX;
    corners[4].x = corners[7].x = width + offset;
    corners[5].x = corners[6].x = -width + offset;

    offset = (1.0f - nearPlane) * offsetY;
    corners[0].y = corners[1].y = height + offset;
    corners[2].y = corners[3].y = -height + offset;

    offset = (1.0f - farPlane) * offsetY;
    corners[4].y = corners[5].y = height + offset;
    corners[6].y = corners[7].y = -height + offset;
    RwV3dTransformPoints(corners, corners, 8, ltm);

    /* The far plane faces along the view, through the far corners */
    camera->frustumPlanes[0].plane.normal = ltm->at;
    camera->frustumPlanes[0].plane.distance =
        corners[4].x * camera->frustumPlanes[0].plane.normal.x +
        corners[4].y * camera->frustumPlanes[0].plane.normal.y +
        corners[4].z * camera->frustumPlanes[0].plane.normal.z;
    FRUSTUMPLANESETCLOSEST(&camera->frustumPlanes[0]);

    /* The near plane faces back, through the near corners */
    FRUSTUMPLANEOPPOSITE(&camera->frustumPlanes[1], &camera->frustumPlanes[0], corners[0]);

    /* Two sides from the far plane's second corner, and the two opposite sides */
    edgeA.x = corners[1].x - corners[5].x;
    edgeA.y = corners[1].y - corners[5].y;
    edgeA.z = corners[1].z - corners[5].z;
    edgeB.x = corners[6].x - corners[5].x;
    edgeB.y = corners[6].y - corners[5].y;
    edgeB.z = corners[6].z - corners[5].z;
    FRUSTUMPLANEFROMEDGES(&camera->frustumPlanes[2], edgeA, edgeB, corners[1]);
    edgeB.x = corners[4].x - corners[5].x;
    edgeB.y = corners[4].y - corners[5].y;
    edgeB.z = corners[4].z - corners[5].z;
    FRUSTUMPLANEFROMEDGES(&camera->frustumPlanes[3], edgeB, edgeA, corners[1]);
    FRUSTUMPLANEOPPOSITE(&camera->frustumPlanes[4], &camera->frustumPlanes[2], corners[3]);
    FRUSTUMPLANEOPPOSITE(&camera->frustumPlanes[5], &camera->frustumPlanes[3], corners[3]);
}

/* The parallel view matrix: from the world into the camera's view, with the view window and
 * offset mapped into [0, 1] */
static RwCamera *CameraBuildParallelViewMatrix(RwCamera *camera) {
    RwReal scale;
    RwV3d row;
    RwMatrix *ltm = &CAMERAFRAME(camera)->ltm;
    RwMatrix *viewMatrix = &camera->viewMatrix;

    scale = camera->recipViewWindow.x * -0.5f;
    row.x = ltm->right.x * scale;
    row.y = ltm->right.y * scale;
    row.z = ltm->right.z * scale;
    /* scale now holds the shift along the view direction */
    scale = -(scale * camera->viewOffset.x);
    row.x += ltm->at.x * scale;
    row.y += ltm->at.y * scale;
    row.z += ltm->at.z * scale;
    viewMatrix->right.x = row.x;
    viewMatrix->up.x = row.y;
    viewMatrix->at.x = row.z;
    viewMatrix->pos.x =
        0.5f - (scale + (ltm->pos.x * row.x + ltm->pos.y * row.y + ltm->pos.z * row.z));

    scale = camera->recipViewWindow.y * -0.5f;
    row.x = ltm->up.x * scale;
    row.y = ltm->up.y * scale;
    row.z = ltm->up.z * scale;
    scale = scale * camera->viewOffset.y;
    row.x += ltm->at.x * scale;
    row.y += ltm->at.y * scale;
    row.z += ltm->at.z * scale;
    viewMatrix->right.y = row.x;
    viewMatrix->up.y = row.y;
    viewMatrix->at.y = row.z;
    viewMatrix->pos.y =
        0.5f - (scale + (ltm->pos.x * row.x + ltm->pos.y * row.y + ltm->pos.z * row.z));

    viewMatrix->right.z = ltm->at.x;
    viewMatrix->up.z = ltm->at.y;
    viewMatrix->at.z = ltm->at.z;
    viewMatrix->pos.z = -(ltm->pos.x * ltm->at.x + ltm->pos.y * ltm->at.y + ltm->pos.z * ltm->at.z);

    RwMatrixOptimize(viewMatrix, NULL);
    return camera;
}

/* Updates a camera when its frame moves: its view matrix, frustum and the frustum's bounding box */
static void *CameraSync(void *object) {
    RwCamera *camera = (RwCamera *)object;

    if (camera->projectionType == rwPERSPECTIVE) {
        CameraBuildPerspViewMatrix(camera);
        CameraBuildPerspClipPlanes(camera);
    } else {
        CameraBuildParallelViewMatrix(camera);
        CameraBuildParallelClipPlanes(camera);
    }
    RwBBoxCalculate(&camera->frustumBoundBox, camera->frustumCorners, 8);
    return object;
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
    if (CAMERAFRAME(camera) != NULL) {
        RwFrameUpdateObjects(CAMERAFRAME(camera));
    }
    return camera;
}

RwCamera *RwCameraSetNearClipPlane(RwCamera *camera, RwReal nearPlane) {
    camera->nearPlane = nearPlane;
    CameraUpdateZShiftScale(camera);
    if (CAMERAFRAME(camera) != NULL) {
        RwFrameUpdateObjects(CAMERAFRAME(camera));
    }
    return camera;
}

RwCamera *RwCameraSetFarClipPlane(RwCamera *camera, RwReal farPlane) {
    camera->farPlane = farPlane;
    CameraUpdateZShiftScale(camera);
    if (CAMERAFRAME(camera) != NULL) {
        RwFrameUpdateObjects(CAMERAFRAME(camera));
    }
    return camera;
}

/* Whether a sphere is outside, crossing or inside a camera's frustum */
RwFrustumTestResult RwCameraFrustumTestSphere(const RwCamera *camera, const RwSphere *sphere) {
    const RwFrustumPlane *frustumPlane = camera->frustumPlanes;
    RwFrustumTestResult result = rwSPHEREINSIDE;
    RwInt32 numPlanes = 6;

    while (numPlanes--) {
        RwReal distance;

        distance = sphere->center.x * frustumPlane->plane.normal.x +
                   sphere->center.y * frustumPlane->plane.normal.y +
                   sphere->center.z * frustumPlane->plane.normal.z;
        distance -= frustumPlane->plane.distance;

        if (distance > sphere->radius) {
            return rwSPHEREOUTSIDE;
        }
        if (distance > -sphere->radius) {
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
RwCamera *RwCameraShowRaster(RwCamera *camera, void *device, RwUInt32 flags) {
    if (RwRasterShowRaster(camera->frameBuffer, device, flags)) {
        return camera;
    }
    return NULL;
}

RwCamera *RwCameraSetProjection(RwCamera *camera, RwCameraProjection projection) {
    switch (projection) {
    case rwPERSPECTIVE:
    case rwPARALLEL:
        camera->projectionType = projection;
        if (CAMERAFRAME(camera) != NULL) {
            RwFrameUpdateObjects(CAMERAFRAME(camera));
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
    if (CAMERAFRAME(camera) != NULL) {
        RwFrameUpdateObjects(CAMERAFRAME(camera));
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
    RWOBJECTINITIALIZE(&camera->object, rwCAMERA, 0);
    camera->sync = CameraSync;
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
