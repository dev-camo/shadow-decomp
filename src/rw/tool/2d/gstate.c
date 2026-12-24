/* RenderWare 2D toolkit: opening and closing the toolkit for a camera, the current
 * transformation stack, and the matrices that take the transformation to the camera's view. */
#include "rw/rt2d.h"

Rt2dGlobalVars Rt2dGlobals;

/* The camera's end update */
static RwCamera *PS2CameraEndUpdate2d(RwCamera *camera) {
    return Rt2dGlobals.cameraEndUpdate(camera);
}

/* The current transformation */
#define CTM() (Rt2dGlobals.ctmStack[Rt2dGlobals.ctmIndex])

RwBool Rt2dCTMSetIdentity(void) {
    RwMatrixSetIdentity(CTM());
    Rt2dGlobals.deviceMatrixValid = FALSE;
    Rt2dGlobals.pixelSizeValid = FALSE;
    return TRUE;
}

/* The device's x and y steps and origin in the current transformation, at the layer depth for a
 * perspective camera */
RwBool Rt2dDeviceGetStep(RwV2d *xStep, RwV2d *yStep, RwV2d *origin) {
    RwReal depth;
    RwV2d viewWindow;
    RwV2d rasterSize;
    RwV3d v;
    RwMatrix *inverse;

    if (Rt2dGlobals.camera->projectionType == rwPARALLEL) {
        depth = 1.0f;
    } else {
        depth = Rt2dGlobals.layerDepth;
    }
    viewWindow = Rt2dGlobals.viewWindow;
    rasterSize = Rt2dGlobals.rasterSize;
    _rt2dCTMGet();
    inverse = &Rt2dGlobals.inverseDeviceMatrix;

    v.x = -depth * (viewWindow.x / rasterSize.x);
    v.y = 0.0f;
    v.z = 0.0f;
    RwV3dTransformVector(&v, &v, inverse);
    xStep->x = v.x;
    xStep->y = v.y;

    v.x = 0.0f;
    v.y = depth * (viewWindow.y / rasterSize.y);
    v.z = 0.0f;
    RwV3dTransformVector(&v, &v, inverse);
    yStep->x = v.x;
    yStep->y = v.y;

    v.x = 0.5f * viewWindow.x * depth;
    v.y = 0.5f * -viewWindow.y * depth;
    v.z = 0.0f;
    RwV3dTransformPoint(&v, &v, inverse);
    origin->x = v.x;
    origin->y = v.y;
    return TRUE;
}

RwReal _rt2dGetTolerance(void) {
    if (!Rt2dGlobals.pixelSizeValid) {
        RwV3d v;

        _rt2dCTMGet();
        v.x = Rt2dGlobals.field_0x324 *
              (Rt2dGlobals.layerDepth * (Rt2dGlobals.viewWindow.x / Rt2dGlobals.rasterSize.x));
        v.y = 0.0f;
        v.z = 0.0f;
        RwV3dTransformVector(&v, &v, &Rt2dGlobals.inverseDeviceMatrix);
        Rt2dGlobals.pixelSizeValid = TRUE;
        Rt2dGlobals.pixelSizeSq = v.x * v.x + v.y * v.y + v.z * v.z;
    }
    return Rt2dGlobals.pixelSizeSq;
}

RwBool Rt2dDeviceSetFlat(RwReal depth) {
    if (depth > 0.0f) {
        Rt2dGlobals.layerDepth = depth;
        Rt2dGlobals.deviceMatrixValid = FALSE;
        return TRUE;
    }
    return FALSE;
}

/* Opens the toolkit for a camera, wrapping the camera's end update */
void Rt2dOpen(RwCamera *camera) {
    Rt2dGlobals.field_0x31C = 0;
    _rt2dTriangulateOpen();
    _rt2dPathOpen();
    _rt2dBrushOpen();
    _rt2dFontOpen();
    _rt2dObjectOpen();
    _rt2dGstateOpen();

    if (camera != NULL) {
        RwRaster *raster = camera->frameBuffer;

        if (raster != NULL) {
            RwInt32 width = raster->width;
            RwInt32 height = raster->height;

            Rt2dGlobals.rasterSize.x = width;
            Rt2dGlobals.rasterSize.y = height;
            Rt2dGlobals.viewWindow.x = 2.0f * camera->viewWindow.x;
            Rt2dGlobals.viewWindow.y = 2.0f * camera->viewWindow.y;
            if (camera->endUpdate != PS2CameraEndUpdate2d && Rt2dGlobals.camera != camera) {
                Rt2dGlobals.cameraEndUpdate = camera->endUpdate;
                camera->endUpdate = PS2CameraEndUpdate2d;
            }
            Rt2dGlobals.camera = camera;
            Rt2dGlobals.deviceMatrixValid = FALSE;
            Rt2dGlobals.field_0x338.x = 0.0f;
            Rt2dGlobals.field_0x338.y = 0.0f;
            if (Rt2dGlobals.viewWindow.x > Rt2dGlobals.viewWindow.y) {
                Rt2dGlobals.aspect.x = Rt2dGlobals.viewWindow.x / Rt2dGlobals.viewWindow.y;
                Rt2dGlobals.aspect.y = 1.0f;
            } else {
                Rt2dGlobals.aspect.x = 1.0f;
                Rt2dGlobals.aspect.y = Rt2dGlobals.viewWindow.y / Rt2dGlobals.viewWindow.x;
            }
        }
    } else {
        Rt2dGlobals.camera = camera;
    }
}

void Rt2dClose(void) {
    _rt2dGstateClose();
    _rt2dObjectClose();
    _rt2dFontClose();
    _rt2dBrushClose();
    _rt2dPathClose();
    _rt2dTriangulateClose();
    Rt2dGlobals.camera = NULL;
}

void _rt2dGstateClose(void) {
    RwInt32 i;

    for (i = 0; i < rt2dCTMSTACKSIZE; i++) {
        if (Rt2dGlobals.ctmStack[i] != NULL) {
            RwMatrixDestroy(Rt2dGlobals.ctmStack[i]);
            Rt2dGlobals.ctmStack[i] = NULL;
        }
    }
    Rt2dGlobals.ctmIndex = 0;
    if (Rt2dGlobals.field_0x944 != NULL) {
        RwFree(Rt2dGlobals.field_0x944);
        Rt2dGlobals.field_0x944 = NULL;
        Rt2dGlobals.field_0x948 = 0;
    }
}

RwBool _rt2dGstateOpen(void) {
    RwInt32 i;

    Rt2dGlobals.ctmIndex = 0;
    Rt2dGlobals.ctmStack[0] = RwMatrixCreate();
    Rt2dCTMSetIdentity();
    Rt2dGlobals.field_0x324 = 0.5f;
    Rt2dGlobals.pixelSizeValid = FALSE;
    Rt2dDeviceSetFlat(1.0f);
    Rt2dGlobals.field_0x330 = 7;
    RwMatrixSetIdentity(&Rt2dGlobals.baseMatrix);
    for (i = 0; i < rt2dVERTEXBUFFERSIZE; i++) {
        Rt2dGlobals.indices[i] = i;
    }
    for (i = 1; i < rt2dCTMSTACKSIZE; i++) {
        Rt2dGlobals.ctmStack[i] = NULL;
    }
    Rt2dGlobals.camera = NULL;
    Rt2dGlobals.field_0x338.x = 0.0f;
    Rt2dGlobals.field_0x338.y = 0.0f;
    Rt2dGlobals.aspect.x = 1.0f;
    Rt2dGlobals.aspect.y = 1.0f;
    Rt2dGlobals.field_0x944 = NULL;
    Rt2dGlobals.field_0x948 = 0;
    return TRUE;
}

RwBool Rt2dCTMPush(void) {
    RwBool result = Rt2dGlobals.ctmIndex < rt2dCTMSTACKSIZE - 1;

    if (result) {
        Rt2dGlobals.ctmIndex++;
        if (Rt2dGlobals.ctmStack[Rt2dGlobals.ctmIndex] == NULL) {
            Rt2dGlobals.ctmStack[Rt2dGlobals.ctmIndex] = RwMatrixCreate();
        }
        *Rt2dGlobals.ctmStack[Rt2dGlobals.ctmIndex] =
            *Rt2dGlobals.ctmStack[Rt2dGlobals.ctmIndex - 1];
    }
    return result;
}

RwBool Rt2dCTMPop(void) {
    RwBool result = Rt2dGlobals.ctmIndex > 0;

    if (result) {
        Rt2dGlobals.ctmIndex--;
        Rt2dGlobals.deviceMatrixValid = FALSE;
        Rt2dGlobals.pixelSizeValid = FALSE;
    }
    return result;
}

RwBool Rt2dCTMScale(RwReal x, RwReal y) {
    RwV3d scale;

    scale.x = x;
    scale.y = y;
    scale.z = 1.0f;
    RwMatrixScale(CTM(), &scale, rwCOMBINEPRECONCAT);
    Rt2dGlobals.deviceMatrixValid = FALSE;
    Rt2dGlobals.pixelSizeValid = FALSE;
    return TRUE;
}

RwBool Rt2dCTMTranslate(RwReal x, RwReal y) {
    RwV3d translation;

    translation.x = x;
    translation.y = y;
    translation.z = 0.0f;
    RwMatrixTranslate(CTM(), &translation, rwCOMBINEPRECONCAT);
    Rt2dGlobals.deviceMatrixValid = FALSE;
    Rt2dGlobals.pixelSizeValid = FALSE;
    return TRUE;
}

/* The current transformation in the camera's frame: scaled to the layer depth and the view
 * window, with y down from the view window's top left */
RwMatrix *_rt2dCTMGet(void) {
    if (!Rt2dGlobals.deviceMatrixValid) {
        RwMatrix matrix;
        RwV3d scale;
        RwV3d translation;
        RwV2d viewWindow;
        RwReal depth;
        RwReal size;

        if (Rt2dGlobals.camera->projectionType == rwPARALLEL) {
            depth = 1.0f;
        } else {
            depth = Rt2dGlobals.layerDepth;
        }
        RwMatrixMultiply(&matrix, CTM(), &Rt2dGlobals.baseMatrix);
        scale.x = depth;
        viewWindow = Rt2dGlobals.viewWindow;
        scale.y = depth;
        scale.z = 1.0f;
        RwMatrixScale(&matrix, &scale, rwCOMBINEPOSTCONCAT);

        size = viewWindow.x < viewWindow.y ? viewWindow.x : viewWindow.y;
        scale.x = -size;
        scale.y = size;
        scale.z = 1.0f;
        RwMatrixScale(&matrix, &scale, rwCOMBINEPOSTCONCAT);

        translation.x = 0.5f * viewWindow.x * depth;
        translation.y = -(0.5f * viewWindow.y * depth);
        translation.z = 0.0f;
        RwMatrixTranslate(&matrix, &translation, rwCOMBINEPOSTCONCAT);

        Rt2dGlobals.deviceMatrix = matrix;
        RwMatrixInvert(&Rt2dGlobals.inverseDeviceMatrix, &matrix);
        Rt2dGlobals.deviceMatrixValid = TRUE;
    }
    RwMatrixMultiply(&Rt2dGlobals.ltm, &Rt2dGlobals.deviceMatrix,
                     RwFrameGetLTM(RwCameraGetFrame(Rt2dGlobals.camera)));
    return &Rt2dGlobals.ltm;
}
