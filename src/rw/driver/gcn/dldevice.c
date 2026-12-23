/* RenderWare GameCube device: the device's system function (opening, starting and stopping the
 * device, its video modes and standard functions), the camera begin/end update, clear and raster
 * show functions, copying the frame buffer into a camera texture, and the triple buffered display:
 * frames are copied to alternating external frame buffers, queued with a GX FIFO breakpoint and a
 * draw sync token, and shown on the retrace after the GPU reaches them. */
#include "rw/rpworld.h"
#include <dolphin/gx.h>
#include <dolphin/mtx.h>
#include <dolphin/os.h>
#include <dolphin/vi.h>
#include "layout_check.h"

/* video modes */
#define rwVIDEOMODEEXCLUSIVE 0x1

/* The TV format of a custom render mode */
#define TVFORMATCUSTOM 42

/* The device ID of the GameCube (inferred) */
#define rwDEVICE_GAMECUBE 3

/* The largest texture side */
#define MAXTEXTURESIZE 1024

/* The memory hint of the frame buffers and the FIFO (inferred) */
#define rwMEMHINT_FRAMEBUFFERS (rwMEMHINTDUR_GLOBAL | rwID_DRIVERMODULE)

/* A device standard function and the standard it implements */
typedef struct RwStandard {
    RwInt32 nStandard;
    RwStandardFunc fpStandard;
} RwStandard;
CHECK_SIZEOF(RwStandard, 0x8);

/* The device's state (inferred) */
typedef struct GameCubeDeviceState {
    RwCamera *camera;
    RwMemoryFunctions *memoryFuncs;
} GameCubeDeviceState;
CHECK_SIZEOF(GameCubeDeviceState, 0x8);

/* A queued frame: the external frame buffer it is copied to and the FIFO position after it */
typedef struct FrameQueueEntry {
    void *frameBuffer;
    void *breakPoint;
} FrameQueueEntry;
CHECK_SIZEOF(FrameQueueEntry, 0x8);

/* Whether the frame buffer is cleared as it is copied to an external frame buffer */
static RwInt32 _RwDlCopyClear = 0;

/* The pixel format the frame buffer is set up with, and the one it has */
RwInt32 _RwDlPixelFormat = 0;
RwInt32 _RwDlCurPixelFormat = 0;

/* The TV format, or TVFORMATCUSTOM for a render mode given by the application */
RwInt32 _RwGameCubeVideoMode = 0;

/* The video modes of NTSC, PAL and MPAL, and of the render mode in use */
static RwVideoMode _RwDlVideoModes[4] = {
    {640, 480, 24, rwVIDEOMODEEXCLUSIVE, 0, 0},
    {640, 528, 24, rwVIDEOMODEEXCLUSIVE, 0, 0},
    {640, 480, 24, rwVIDEOMODEEXCLUSIVE, 0, 0},
    {0, 0, 0, rwVIDEOMODEEXCLUSIVE, 0, 0},
};

/* Non-zero while frames are drawn in two halves at double height */
RwInt32 _RwDlFSAA = 0;

/* Which half of a double height frame is drawn next: the first while set */
RwInt32 _RwDlFSAATop = 1;

/* The memory of the FIFO and the external frame buffers */
static void *_RwDl_FIFO_XFB = NULL;

/* The size of the GX FIFO */
static RwInt32 _RwDlFifoSize = 0x40000;

/* The two external frame buffers, which the shown one and the copy target alternate between */
static void *_RwGCXFB1 = NULL;
static void *_RwGCXFB2 = NULL;

/* The external frame buffer the next frame is copied to.
 *
 * Matching workaround: volatile, although only task level code uses it. The original loads it at
 * each read in source order; without the qualifier _rwDlRasterShowRaster keeps its eight loads and
 * two stores of it but schedules the loads later, and 56 of its 269 words differ (registers and
 * scheduling). Revisit when a source form that keeps those loads in place without the qualifier is
 * found. */
static void *volatile _RwGCXFBCopy = NULL;

/* The external frame buffer being shown. Volatile: the pre-retrace callback
 * _rwDlVIPreRetraceCallback and the breakpoint callback _rwDlBreakPtCallback read it. */
static void *volatile _RwGCXFBDisp = NULL;

/* The frame queue: the frame the GPU is drawing, the next free entry, and the token entries the
 * frames' draw sync tokens are written to and read from. Volatile: they are shared with the
 * interrupt callbacks, and every reader rereads them with no store in between */
static volatile RwInt32 _RwDlFrameCurrent = 0;
static volatile RwInt32 _RwDlFrameNew = 0;
static volatile RwInt32 _RwDlFrameTokenNew = 0;
static volatile RwInt32 _RwDlFrameTokenCurrent = 0;

/* Whether the display is still black from starting the device */
static RwInt32 _RwDlFirstFrame = 1;

/* Whether the GX FIFO breakpoint is enabled */
static RwInt32 _RwDlBreakPointEnabled = 0;

/* Whether the GPU has drawn a frame that can be shown. Volatile: the device stop request polls it
 * in a loop that rereads it */
static volatile RwInt32 _RwDlFrameReadyOnToken = 0;

/* Whether the GPU reached the shown frame's breakpoint before it was shown */
static RwInt32 _RwDlFrameWait = 0;

/* Whether a frame was shown on this retrace */
static RwInt32 _RwDlFrameGo = 0;

/* The number of entries of the frame queue */
static RwInt32 _RwDlLatency = 3;

/* Retraces since a frame was last shown, and the retraces a frame is shown for at least */
static RwUInt8 _RwDlRetraceCount = 1;
static RwUInt8 _RwDlRetraceMinCount = 1;

/* The camera being updated, and the memory functions the device was registered with */
GameCubeDeviceState dgGGlobals;

/* The render mode */
GXRenderModeObj *_RwDlRenderMode;

/* The frame buffer line the halves of a double height frame are split at */
RwInt32 _RwDlHalfHeight;

/* The FIFO memory and object */
static GXFifoObj *_RwDlDefaultFifoObj;
static void *_RwDlDefaultFifo;

/* The frames' draw sync tokens */
static RwUInt16 _RwDlFrameSwap[4];

/* The threads waiting for the frame queue */
static OSThreadQueue _RwDlWaitingDoneRender;

/* The frame queue */
static FrameQueueEntry _RwGCFrameQueue[3];

/* The render mode given by the application */
static GXRenderModeObj _RwGameCubeRenderModeObj;

/* The view matrix of the camera being updated */
RwMatrix _RwDlInvCamLTM;

/* Shows the next queued frame's position to the GPU: moves the FIFO breakpoint to the frame after
 * it (or disables it when the queue is empty), wakes threads waiting for the queue, and marks a
 * frame as drawn (after both halves of a double height frame) (inferred helper) */
static inline void FrameQueueAdvance(void) {
    static RwInt32 swap = 0; /* counts the halves of a frame drawn in two halves */
    RwInt32 next = (_RwDlFrameCurrent + 1) % _RwDlLatency;

    if (next == _RwDlFrameNew) {
        GXDisableBreakPt();
        _RwDlBreakPointEnabled = 0;
    } else {
        GXEnableBreakPt(_RwGCFrameQueue[next].breakPoint);
    }
    _RwDlFrameCurrent = next;
    OSWakeupThread(&_RwDlWaitingDoneRender);

    if (_RwDlFSAA == 0) {
        _RwDlFrameReadyOnToken = 1;
    } else if (swap == 1) {
        _RwDlFrameReadyOnToken = 1;
        swap = 0;
    } else {
        swap = 1;
    }
}

/* The GX breakpoint callback: the GPU reached the end of a queued frame */
static void _rwDlBreakPtCallback(void) {
    if (_RwGCFrameQueue[_RwDlFrameCurrent].frameBuffer != _RwGCXFBDisp) {
        FrameQueueAdvance();
    } else {
        /* The frame's buffer is still shown; advance after the next retrace */
        _RwDlFrameWait = 1;
    }
}

/* The VI pre-retrace callback: shows the next drawn frame once its draw sync token is reached and
 * the current one has been shown long enough */
static void _rwDlVIPreRetraceCallback(u32 retraceCount) {
    RwInt16 token;

    _RwDlRetraceCount++;
    token = _RwDlFrameSwap[_RwDlFrameTokenCurrent];
    if (_RwDlFrameReadyOnToken == 1 && _rwDlTokenQueryDone(token) &&
        _RwDlRetraceCount >= _RwDlRetraceMinCount) {
        _RwDlRetraceCount = 0;
        _RwGCXFBDisp = (_RwGCXFBDisp == _RwGCXFB1) ? _RwGCXFB2 : _RwGCXFB1;
        VISetNextFrameBuffer(_RwGCXFBDisp);
        if (_RwDlFirstFrame != 0) {
            VISetBlack(FALSE);
            _RwDlFirstFrame = 0;
        }
        VIFlush();
        _RwDlFrameTokenCurrent = (_RwDlFrameTokenCurrent + 1) % _RwDlLatency;
        _RwDlFrameReadyOnToken = 0;
        _RwDlFrameGo = 1;
    }
}

/* The VI post-retrace callback: advances the frame queue that waited for a frame to be shown */
static void _rwDlVIPostRetraceCallback(u32 retraceCount) {
    if (_RwDlFrameWait != 0 && _RwDlFrameGo != 0) {
        FrameQueueAdvance();
        _RwDlFrameWait = 0;
    }
    _RwDlFrameGo = 0;
}

/* The standard function of the standards the device does not implement */
static RwBool _rwDlNullStandard(void *out, void *inOut, RwInt32 numIn) {
    return FALSE;
}

/* Sets the render mode: the given one (and pixel format), or the TV format's default */
static void _rwDlRenderModeSelect(GXRenderModeObj *renderMode, GXPixelFmt pixelFormat) {
    if (renderMode != NULL) {
        GXPixelFmt format;

        _RwGameCubeRenderModeObj = *renderMode;
        _RwDlRenderMode = &_RwGameCubeRenderModeObj;
        _RwGameCubeVideoMode = TVFORMATCUSTOM;
        /* Antialiasing needs the 16-bit pixel format */
        if (_RwDlRenderMode->aa) {
            format = GX_PF_RGB565_Z16;
        } else {
            format = pixelFormat;
        }
        _RwDlPixelFormat = format;
        _RwDlCurPixelFormat = format;
        _RwDlVideoModes[3].width = _RwDlRenderMode->fbWidth;
        _RwDlVideoModes[3].height = _RwDlRenderMode->efbHeight;
        switch (pixelFormat) {
        case GX_PF_RGB8_Z24:
        case GX_PF_RGBA6_Z24:
            _RwDlVideoModes[3].depth = 24;
            break;
        case GX_PF_RGB565_Z16:
            _RwDlVideoModes[3].depth = 16;
            break;
        default:
            RWERRORCORE((E_RW_DEBUGMESSAGE, "Invalid pixel format"));
            break;
        }
    } else {
        switch (VIGetTvFormat()) {
        case VI_NTSC:
            _RwDlRenderMode = &GXNtsc480IntDf;
            _RwGameCubeVideoMode = VI_NTSC;
            break;
        case VI_PAL:
        case VI_EURGB60:
            _RwDlRenderMode = &GXPal528IntDf;
            _RwGameCubeVideoMode = VI_PAL;
            break;
        case VI_MPAL:
            _RwDlRenderMode = &GXMpal480IntDf;
            _RwGameCubeVideoMode = VI_MPAL;
            break;
        default:
            RWERRORCORE((E_RW_DEBUGMESSAGE, "Invalid TV format"));
            break;
        }
    }
}

/* Registers the device's plugins */
RwBool _rwDeviceRegisterPlugin(void) {
    _rwDlRasterPluginAttach();
    _rwDlTexturePluginAttach();
    return TRUE;
}

/* Sets the viewport to the whole frame buffer, jittered for field rendering (inferred helper) */
static inline void SetFrameBufferViewport(GXRenderModeObj *renderMode) {
    if (renderMode->field_rendering) {
        GXSetViewportJitter(0.0f, 0.0f, renderMode->fbWidth, renderMode->xfbHeight, 0.0f, 1.0f,
                            VIGetNextField() ^ 1);
    } else {
        GXSetViewport(0.0f, 0.0f, renderMode->fbWidth, renderMode->xfbHeight, 0.0f, 1.0f);
    }
}

/* Allocates the FIFO and the two external frame buffers (inferred helper) */
static inline RwBool DeviceOpen(RwEngineOpenParams *openParams) {
    GameCubeDisplay *display = (GameCubeDisplay *)openParams->displayID;
    RwInt32 frameBufferSize;
    RwInt32 frameBufferBytes;
    RwUInt8 *first;
    RwUInt8 *second;

    if (display != NULL) {
        _rwDlRenderModeSelect(display->renderMode, display->pixelFormat);
        _RwDlFifoSize = display->fifoSize;
    } else {
        _rwDlRenderModeSelect(NULL, _RwDlPixelFormat);
    }

    frameBufferSize = ((_RwDlRenderMode->fbWidth + 15) & 0xFFF0) * _RwDlRenderMode->xfbHeight;
    frameBufferBytes = frameBufferSize * 2;
    _RwDl_FIFO_XFB = RwMalloc(_RwDlFifoSize + frameBufferBytes * 2 + 31, rwMEMHINT_FRAMEBUFFERS);
    _RwDlDefaultFifo = (void *)(((RwUInt32)_RwDl_FIFO_XFB + 31) & ~31);
    DCInvalidateRange(_RwDlDefaultFifo, _RwDlFifoSize);
    first = (RwUInt8 *)_RwDlDefaultFifo + _RwDlFifoSize;
    second = first + frameBufferBytes;
    _RwGCXFBDisp = first;
    _RwGCXFB1 = first;
    _RwGCXFB2 = second;
    _RwGCXFBCopy = second;
    return TRUE;
}

/* Initializes GX and VI for the render mode and installs the display callbacks (inferred helper) */
static inline RwBool DeviceStart(void) {
    static RwInt32 gxInit = 0; /* whether GX has been initialized */
    GXRenderModeObj *renderMode;
    RwInt32 pixelFormat;

    if (gxInit == 0) {
        _RwDlDefaultFifoObj = GXInit(_RwDlDefaultFifo, _RwDlFifoSize);
        gxInit = 1;
    } else {
        GXFifoObj fifo;

        GXInitFifoBase(&fifo, _RwDlDefaultFifo, _RwDlFifoSize);
        GXSetCPUFifo(&fifo);
        GXSetGPFifo(&fifo);
        GXInitFifoBase(_RwDlDefaultFifoObj, _RwDlDefaultFifo, _RwDlFifoSize);
        GXSetCPUFifo(_RwDlDefaultFifoObj);
        GXSetGPFifo(_RwDlDefaultFifoObj);
    }
    while (GXReadDrawSync() != _RwDlTokenLastSeen) {
        GXSetDrawSync(_RwDlTokenLastSeen);
    }

    renderMode = _RwDlRenderMode;
    pixelFormat = _RwDlPixelFormat;
    VIConfigure(renderMode);
    VISetBlack(TRUE);
    VIFlush();
    SetFrameBufferViewport(renderMode);
    GXSetScissor(0, 0, renderMode->fbWidth, renderMode->efbHeight);
    GXSetScissorBoxOffset(0, 0);
    GXSetDispCopySrc(0, 0, renderMode->fbWidth, renderMode->efbHeight);
    GXSetDispCopyDst(renderMode->fbWidth, renderMode->xfbHeight);
    GXSetCopyFilter(renderMode->aa, renderMode->sample_pattern, GX_TRUE, renderMode->vfilter);
    if (renderMode->aa && renderMode->xfbHeight == renderMode->viHeight) {
        /* Antialiased frames are drawn in two halves */
        GXSetDispCopyYScale(1.0f);
        _RwDlHalfHeight = renderMode->xfbHeight / 2;
        _RwDlFSAA = 1;
        _RwDlFSAATop = 1;
    } else {
        GXSetDispCopyYScale((f32)renderMode->xfbHeight / (f32)renderMode->efbHeight);
        _RwDlFSAA = 0;
    }
    GXSetFieldMode(renderMode->field_rendering, renderMode->xfbHeight < renderMode->viHeight);
    GXSetPixelFmt(pixelFormat, GX_ZC_LINEAR);
    _RwDlFirstFrame = 1;
    VIWaitForRetrace();
    if (_RwDlRenderMode->viTVmode & 1) {
        VIWaitForRetrace();
    }
    GXSetDispCopyGamma(GX_GM_1_0);
    _RwDlRetraceCount = _RwDlRetraceMinCount;
    VISetPreRetraceCallback(_rwDlVIPreRetraceCallback);
    VISetPostRetraceCallback(_rwDlVIPostRetraceCallback);
    GXSetBreakPtCallback(_rwDlBreakPtCallback);
    OSInitThreadQueue(&_RwDlWaitingDoneRender);
    return TRUE;
}

/* Fills in the standard functions: the device's, and _rwDlNullStandard for the others (inferred
 * helper) */
static inline RwBool DeviceStandards(RwStandardFunc *standardFunctions, RwInt32 numStandards) {
    RwStandard rwStandards[] = {
        {rwSTANDARDCAMERABEGINUPDATE, _rwDlCameraBeginUpdate},
        {rwSTANDARDCAMERAENDUPDATE, _rwDlCameraEndUpdate},
        {rwSTANDARDCAMERACLEAR, _rwDlCameraClear},
        {rwSTANDARDRASTERSHOWRASTER, _rwDlRasterShowRaster},
        {rwSTANDARDRGBTOPIXEL, _rwDlRGBToPixel},
        {rwSTANDARDPIXELTORGB, _rwDlPixelToRGB},
        {rwSTANDARDRASTERSETIMAGE, _rwDlRasterSetFromImage},
        {rwSTANDARDIMAGEGETRASTER, _rwDlImageGetFromRaster},
        {rwSTANDARDRASTERDESTROY, _rwDlRasterDestroy},
        {rwSTANDARDRASTERCREATE, _rwDlRasterCreate},
        {rwSTANDARDIMAGEFINDRASTERFORMAT, _rwDlImageFindRasterFormat},
        {rwSTANDARDTEXTURESETRASTER, _rwDlTextureSetRaster},
        {rwSTANDARDRASTERLOCK, _rwDlRasterLock},
        {rwSTANDARDRASTERUNLOCK, _rwDlRasterUnlock},
        {rwSTANDARDRASTERLOCKPALETTE, _rwDlRasterLockPalette},
        {rwSTANDARDRASTERUNLOCKPALETTE, _rwDlRasterUnlockPalette},
        {rwSTANDARDRASTERCLEAR, _rwDlRasterClear},
        {rwSTANDARDRASTERCLEARRECT, _rwDlRasterClearRect},
        {rwSTANDARDRASTERRENDER, _rwDlRasterRender},
        {rwSTANDARDRASTERRENDERSCALED, _rwDlRasterRenderScaled},
        {rwSTANDARDRASTERRENDERFAST, _rwDlRasterRenderFast},
        {rwSTANDARDSETRASTERCONTEXT, _rwDlSetRasterContext},
        {rwSTANDARDRASTERSUBRASTER, _rwDlRasterSubRaster},
        {rwSTANDARDNATIVETEXTUREGETSIZE, _rwDlNativeTextureGetSize},
        {rwSTANDARDNATIVETEXTUREWRITE, _rwDlNativeTextureWrite},
        {rwSTANDARDNATIVETEXTUREREAD, _rwDlNativeTextureRead},
        {rwSTANDARDRASTERGETMIPLEVELS, _rwDlRasterGetNumMipLevels},
    };
    RwInt32 i;
    RwInt32 numDriverFunctions = sizeof(rwStandards) / sizeof(RwStandard);

    for (i = 0; i < numStandards; i++) {
        standardFunctions[i] = _rwDlNullStandard;
    }

    /* The range check reads the first entry for every entry */
    while (numDriverFunctions--) {
        if (rwStandards->nStandard < numStandards && rwStandards->nStandard >= 0) {
            standardFunctions[rwStandards[numDriverFunctions].nStandard] =
                rwStandards[numDriverFunctions].fpStandard;
        }
    }
    return TRUE;
}

/* The device's system function */
static RwBool _rwDlSystem(RwInt32 request, void *out, void *inOut, RwInt32 numIn) {
    switch (request) {
    case rwDEVICESYSTEMUSEMODE:
        return numIn < 1;
    case rwDEVICESYSTEMGETNUMMODES:
        *(RwInt32 *)out = 1;
        return TRUE;
    case rwDEVICESYSTEMGETMODEINFO:
        if (numIn < 1) {
            RwVideoMode *videoMode = (RwVideoMode *)out;

            switch (_RwGameCubeVideoMode) {
            case VI_NTSC:
                *videoMode = _RwDlVideoModes[0];
                break;
            case VI_PAL:
            case VI_EURGB60:
                *videoMode = _RwDlVideoModes[1];
                break;
            case VI_MPAL:
                *videoMode = _RwDlVideoModes[2];
                break;
            case TVFORMATCUSTOM:
                *videoMode = _RwDlVideoModes[3];
                break;
            }
            return TRUE;
        }
        return FALSE;
    case rwDEVICESYSTEMGETMODE:
        *(RwInt32 *)out = 0;
        return TRUE;
    case rwDEVICESYSTEMFOCUS:
        return TRUE;
    case rwDEVICESYSTEMREGISTER:
        *(RwDevice *)out = *_rwDeviceGetHandle();
        dgGGlobals.memoryFuncs = (RwMemoryFunctions *)inOut;
        return TRUE;
    case rwDEVICESYSTEMOPEN:
        return DeviceOpen((RwEngineOpenParams *)inOut);
    case rwDEVICESYSTEMCLOSE:
        GXFlush();
        RwFree(_RwDl_FIFO_XFB);
        _RwGCXFBDisp = NULL;
        _RwGCXFB1 = NULL;
        _RwGCXFB2 = NULL;
        _RwGCXFBCopy = NULL;
        _RwDlDefaultFifo = NULL;
        _RwDl_FIFO_XFB = NULL;
        return TRUE;
    case rwDEVICESYSTEMSTART:
        return DeviceStart();
    case rwDEVICESYSTEMFINALIZESTART:
        _rwDlRenderStateOpen();
        return TRUE;
    case rwDEVICESYSTEMINITIATESTOP:
        _rwDlRenderStateClose();
        return TRUE;
    case rwDEVICESYSTEMSTOP:
        /* Waits for the queued frames to be shown */
        while (_RwDlFrameReadyOnToken == 1 || _RwDlFrameTokenNew != _RwDlFrameTokenCurrent) {
        }
        return TRUE;
    case rwDEVICESYSTEMINITPIPELINE:
        return TRUE;
    case rwDEVICESYSTEMSTANDARDS:
        return DeviceStandards((RwStandardFunc *)out, numIn);
    case rwDEVICESYSTEMGETMAXTEXTURESIZE:
        *(RwInt32 *)out = MAXTEXTURESIZE;
        return TRUE;
    case rwDEVICESYSTEMGETID:
        *(RwUInt16 *)out = rwDEVICE_GAMECUBE;
        return TRUE;
    }
    return FALSE;
}

/* The projection of the camera being updated */
static f32 projVector[7] = {GX_PERSPECTIVE, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f};

/* Clears a camera's raster: by drawing a rectangle, or with the next frame buffer copy when
 * clearing with copies */
RwBool _rwDlCameraClear(void *out, void *inOut, RwInt32 numIn) {
    RwCamera *camera = (RwCamera *)out;
    RwRGBA *color = (RwRGBA *)inOut;

    if (_RwDlCopyClear == 0) {
        RwRaster *raster = camera->frameBuffer;
        RwRect rect;

        if (_RwDlFSAA == 0) {
            rect.x = raster->nOffsetX;
            rect.y = raster->nOffsetY;
            rect.w = raster->width;
            rect.h = raster->height;
        } else {
            rect.x = raster->nOffsetX;
            rect.y = raster->nOffsetY * 2;
            rect.w = raster->width;
            rect.h = raster->height * 2;
        }
        _rwDlRasterCamera_ZClearRect(raster, &rect, color, numIn);
    } else if (numIn & rwCAMERACLEARIMAGE) {
        GXColor clearColor = *(GXColor *)color;

        GXSetCopyClear(clearColor, 0xFFFFFF);
    }
    return TRUE;
}

/* Begins a camera's update: its view matrix and projection, and the viewport and scissor box of
 * its raster */
RwBool _rwDlCameraBeginUpdate(void *out, void *inOut, RwInt32 numIn) {
    RwCamera *camera = (RwCamera *)inOut;
    RwMatrix viewOffset;
    RwRaster *raster;

    GXSetCurrentGXThread();
    dgGGlobals.camera = camera;

    /* The camera's view offset as a matrix: unit right and up vectors, the view direction offset
     * by (-x, y) of the view offset and the position by (x, -y); the identity for a zero offset */
    viewOffset.flags = 0;
    viewOffset.right.x = 1.0f;
    viewOffset.right.y = 0.0f;
    viewOffset.right.z = 0.0f;
    viewOffset.up.x = 0.0f;
    viewOffset.up.y = 1.0f;
    viewOffset.up.z = 0.0f;
    viewOffset.at.x = -camera->viewOffset.x;
    viewOffset.at.y = camera->viewOffset.y;
    viewOffset.at.z = 1.0f;
    viewOffset.pos.x = camera->viewOffset.x;
    viewOffset.pos.y = -camera->viewOffset.y;
    viewOffset.pos.z = 0.0f;
    _RwDlInvCamLTM.flags = rwMATRIXTYPEORTHONORMAL | rwMATRIXINTERNALIDENTITY;
    RwMatrixInvert(&_RwDlInvCamLTM, RwFrameGetLTM((RwFrame *)camera->object.parent));
    RwMatrixTransform(&_RwDlInvCamLTM, &viewOffset, rwCOMBINEPOSTCONCAT);

    projVector[1] = camera->recipViewWindow.x;
    projVector[3] = camera->recipViewWindow.y;
    if (camera->projectionType == rwPARALLEL) {
        projVector[0] = GX_ORTHOGRAPHIC;
        projVector[5] = -1.0f / (camera->farPlane - camera->nearPlane);
        projVector[6] = camera->farPlane * projVector[5];
    } else {
        projVector[0] = GX_PERSPECTIVE;
        projVector[5] = -camera->nearPlane / (camera->farPlane - camera->nearPlane);
        projVector[6] = camera->farPlane * projVector[5];
    }
    GXSetProjectionv(projVector);

    raster = camera->frameBuffer;
    /* A camera texture. The original tests the bits of rwRASTERTYPECAMERATEXTURE, so other raster
     * types with bit 0 or bit 2 set take this path too */
    if (raster->cType & rwRASTERTYPECAMERATEXTURE) {
        /* its pixel format has alpha when the raster has */
        if (RWPLUGINOFFSET(RwGameCubeRasterExt, raster->parent, _RwGameCubeRasterExtOffset)->flags &
            rwGAMECUBERASTERHASALPHA) {
            if (_RwDlCurPixelFormat != GX_PF_RGBA6_Z24) {
                GXSetPixelFmt(GX_PF_RGBA6_Z24, GX_ZC_LINEAR);
                _RwDlCurPixelFormat = GX_PF_RGBA6_Z24;
            }
        } else if (_RwDlCurPixelFormat != GX_PF_RGB8_Z24) {
            GXSetPixelFmt(GX_PF_RGB8_Z24, GX_ZC_LINEAR);
            _RwDlCurPixelFormat = GX_PF_RGB8_Z24;
        }
        GXSetViewport(raster->nOffsetX, raster->nOffsetY, raster->width, raster->height, 0.0f,
                      1.0f);
        GXSetScissor(raster->nOffsetX, raster->nOffsetY, raster->width, raster->height);
        GXSetScissorBoxOffset(0, 0);
    } else {
        if (_RwDlCurPixelFormat != _RwDlPixelFormat) {
            GXSetPixelFmt(_RwDlPixelFormat, GX_ZC_LINEAR);
            _RwDlCurPixelFormat = _RwDlPixelFormat;
        }
        if (_RwDlFSAA == 0) {
            if (_RwDlRenderMode->field_rendering) {
                GXSetViewportJitter(raster->nOffsetX, raster->nOffsetY, raster->width,
                                    raster->height, 0.0f, 1.0f, VIGetNextField() ^ 1);
            } else {
                GXSetViewport(raster->nOffsetX, raster->nOffsetY, raster->width, raster->height,
                              0.0f, 1.0f);
            }
            GXSetScissor(raster->nOffsetX, raster->nOffsetY, raster->width, raster->height);
        } else {
            if (_RwDlRenderMode->field_rendering) {
                GXSetViewportJitter(raster->nOffsetX, raster->nOffsetY, raster->width,
                                    raster->height, 0.0f, 1.0f, VIGetNextField() ^ 1);
            } else {
                GXSetViewport(raster->nOffsetX, raster->nOffsetY * 2, raster->width,
                              raster->height * 2, 0.0f, 1.0f);
            }

            if (_RwDlFSAATop != 0) {
                if ((raster->nOffsetY + raster->height) * 2 <= _RwDlHalfHeight + 2) {
                    GXSetScissor(raster->nOffsetX, raster->nOffsetY * 2, _RwDlRenderMode->fbWidth,
                                 raster->height * 2);
                } else if (raster->nOffsetY * 2 > _RwDlHalfHeight + 2) {
                    GXSetScissor(0, 0, _RwDlRenderMode->fbWidth, _RwDlHalfHeight + 2);
                } else {
                    GXSetScissor(raster->nOffsetX, raster->nOffsetY * 2, _RwDlRenderMode->fbWidth,
                                 _RwDlHalfHeight + 2);
                }
                GXSetScissorBoxOffset(0, 0);
            } else {
                if (raster->nOffsetY * 2 >= _RwDlHalfHeight - 2) {
                    GXSetScissor(raster->nOffsetX, raster->nOffsetY * 2, _RwDlRenderMode->fbWidth,
                                 raster->height * 2);
                } else if ((raster->nOffsetY + raster->height) * 2 < _RwDlHalfHeight + 2) {
                    GXSetScissor(0, _RwDlHalfHeight - 2, _RwDlRenderMode->fbWidth,
                                 _RwDlHalfHeight + 2);
                } else {
                    GXSetScissor(raster->nOffsetX, _RwDlHalfHeight - 2, _RwDlRenderMode->fbWidth,
                                 raster->height * 2);
                }
                GXSetScissorBoxOffset(0, _RwDlHalfHeight - 2);
            }
        }
    }
    return TRUE;
}

/* Ends a camera's update */
RwBool _rwDlCameraEndUpdate(void *out, void *inOut, RwInt32 numIn) {
    dgGGlobals.camera = NULL;
    return TRUE;
}

/* Whether the frame queue is full (inferred helper) */
static inline RwBool FrameQueueFull(void) {
    RwBool full = FALSE;

    if (_RwDlFrameNew - _RwDlFrameCurrent == -1 ||
        _RwDlLatency - 1 == _RwDlFrameNew - _RwDlFrameCurrent) {
        full = TRUE;
    }
    return full;
}

/* Queues the frame copied to the next external frame buffer, ending at the FIFO's write position,
 * with the draw sync token when withToken is set, and enables the breakpoint at its end */
#define FRAMEQUEUEADD(writePointer, withToken)                                                     \
    do {                                                                                           \
        BOOL enabled_ = OSDisableInterrupts();                                                     \
                                                                                                   \
        _RwGCFrameQueue[_RwDlFrameNew].breakPoint = (writePointer);                                \
        _RwGCFrameQueue[_RwDlFrameNew].frameBuffer = _RwGCXFBCopy;                                 \
        if (withToken) {                                                                           \
            _RwDlFrameSwap[_RwDlFrameTokenNew] = _RwDlTokenCurrent;                                \
        }                                                                                          \
        _RwDlFrameNew = (_RwDlFrameNew + 1) % _RwDlLatency;                                        \
        if (withToken) {                                                                           \
            _RwDlFrameTokenNew = (_RwDlFrameTokenNew + 1) % _RwDlLatency;                          \
        }                                                                                          \
        OSRestoreInterrupts(enabled_);                                                             \
                                                                                                   \
        if (_RwDlBreakPointEnabled == 0) {                                                         \
            _RwDlBreakPointEnabled = 1;                                                            \
            GXEnableBreakPt(writePointer);                                                         \
        }                                                                                          \
    } while (0)

/* Sets the draw sync token and moves to the next (inferred helper) */
static inline void SetDrawSyncToken(void) {
    GXSetDrawSync(_RwDlTokenCurrent);
    _RwDlTokenCurrent = (_RwDlTokenCurrent + 1) % rwGAMECUBEMAXSYNCTOKEN;
}

/* Swaps the external frame buffer the next frame is copied to (inferred helper) */
static inline void SwapCopyFrameBuffer(void) {
    _RwGCXFBCopy = (_RwGCXFBCopy == _RwGCXFB1) ? _RwGCXFB2 : _RwGCXFB1;
}

/* Shows the frame: copies the frame buffer to the next external frame buffer and queues it to be
 * shown, waiting while the queue is full; a double height frame is copied in two halves */
RwBool _rwDlRasterShowRaster(void *out, void *inOut, RwInt32 numIn) {
    BOOL enabled;
    void *readPointer;
    void *writePointer;
    /* Matching workaround: volatile. The original stores the flag to the stack and reloads it at
     * once before the compare, which the compiler only emits for a volatile object; without the
     * qualifier _rwDlRasterShowRaster is 264 words against the original 269, 244 of them differing.
     * Revisit when a source form without the qualifier reproduces the reload. */
    volatile RwBool full;

    enabled = OSDisableInterrupts();
    full = FrameQueueFull() != FALSE;
    if (full == TRUE) {
        OSSleepThread(&_RwDlWaitingDoneRender);
    }
    OSRestoreInterrupts(enabled);

    if (_RwDlFSAA == 0) {
        GXFlush();
        GXGetFifoPtrs(GXGetCPUFifo(), &readPointer, &writePointer);
        FRAMEQUEUEADD(writePointer, TRUE);
        GXCopyDisp(_RwGCXFBCopy, (GXBool)_RwDlCopyClear);
        SetDrawSyncToken();
        GXFlush();
        SwapCopyFrameBuffer();
    } else if (_RwDlFSAATop != 0) {
        /* The first half */
        GXFlush();
        GXGetFifoPtrs(GXGetCPUFifo(), &readPointer, &writePointer);
        FRAMEQUEUEADD(writePointer, FALSE);
        GXCopyDisp(_RwGCXFBCopy, (GXBool)_RwDlCopyClear);
        SetDrawSyncToken();
        GXFlush();
        _RwDlFSAATop = 0;
    } else {
        /* The second half, copied below the first */
        RwInt32 width;

        GXFlush();
        GXGetFifoPtrs(GXGetCPUFifo(), &readPointer, &writePointer);
        FRAMEQUEUEADD(writePointer, TRUE);
        GXSetCopyClamp(GX_CLAMP_BOTTOM);
        GXSetDispCopySrc(0, 2, _RwDlRenderMode->fbWidth, _RwDlRenderMode->efbHeight - 2);
        width = (_RwDlRenderMode->fbWidth + 15) & 0xFFF0;
        GXCopyDisp((RwUInt8 *)_RwGCXFBCopy + width * (_RwDlRenderMode->efbHeight - 2) * 2,
                   (GXBool)_RwDlCopyClear);
        SetDrawSyncToken();
        GXSetCopyClamp(GX_CLAMP_TOP | GX_CLAMP_BOTTOM);
        GXSetDispCopySrc(0, 0, _RwDlRenderMode->fbWidth, _RwDlRenderMode->efbHeight);
        GXFlush();
        SwapCopyFrameBuffer();
        _RwDlFSAATop = 1;
    }
    return TRUE;
}

/* The device */
RwDevice *_rwDeviceGetHandle(void) {
    static RwDevice rwDlDriverDevice = {
        1.0f,
        _rwDlSystem,
        0.0f,
        0.99999994f,
        _rwDlSetRenderState,
        _rwDlGetRenderState,
        _rwDlIm2DRenderLine,
        _rwDlIm2DRenderTriangle,
        _rwDlIm2DRenderPrimitive,
        _rwDlIm2DRenderIndexedPrimitive,
        NULL,
        NULL,
        NULL,
        NULL,
    };

    return &rwDlDriverDevice;
}

/* Loads a matrix (or the identity) times the camera's view matrix as GX's position matrix, and as
 * its normal matrix when normals is set */
void _rwDlTransformSetup(RwMatrix *matrix, RwBool normals) {
    RwMatrix viewMatrix;
    RwMatrix *transform;
    Mtx gxMatrix;

    if (matrix != NULL) {
        viewMatrix.flags = rwMATRIXTYPEORTHONORMAL | rwMATRIXINTERNALIDENTITY;
        RwMatrixMultiply(&viewMatrix, matrix, &_RwDlInvCamLTM);
        transform = &viewMatrix;
    } else {
        transform = &_RwDlInvCamLTM;
    }

    /* The right, up, at and pos vectors become the columns of GX's matrix, with their x and z
     * components negated */
    gxMatrix[0][0] = -transform->right.x;
    gxMatrix[0][1] = -transform->up.x;
    gxMatrix[0][2] = -transform->at.x;
    gxMatrix[0][3] = -transform->pos.x;
    gxMatrix[1][0] = transform->right.y;
    gxMatrix[1][1] = transform->up.y;
    gxMatrix[1][2] = transform->at.y;
    gxMatrix[1][3] = transform->pos.y;
    gxMatrix[2][0] = -transform->right.z;
    gxMatrix[2][1] = -transform->up.z;
    gxMatrix[2][2] = -transform->at.z;
    gxMatrix[2][3] = -transform->pos.z;
    GXLoadPosMtxImm(gxMatrix, GX_PNMTX0);
    if (normals) {
        GXLoadNrmMtxImm(gxMatrix, GX_PNMTX0);
    }
    GXSetCurrentMtx(GX_PNMTX0);
}

/* Copies the frame buffer behind a sub raster of a camera texture into the texture, halved with a
 * box filter when halve is set */
void RwGameCubeCameraTextureFlush(RwRaster *raster, RwBool halve) {
    RwRaster *parent = raster->parent;
    RwGameCubeRasterExt *rasterExt =
        RWPLUGINOFFSET(RwGameCubeRasterExt, parent, _RwGameCubeRasterExtOffset);
    RwInt32 offset;

    GXSetCopyFilter(GX_FALSE, NULL, GX_FALSE, NULL);
    if (halve) {
        GXSetTexCopySrc(raster->nOffsetX * 2, raster->nOffsetY * 2, raster->width * 2,
                        raster->height * 2);
    } else {
        GXSetTexCopySrc(raster->nOffsetX, raster->nOffsetY, raster->width, raster->height);
    }
    GXSetTexCopyDst(parent->width, parent->height, rasterExt->texFormat, halve);

    /* The offset of the sub raster's first tile */
    switch (parent->depth) {
    case 4:
        offset = ((raster->nOffsetX << 3) + ((parent->width + 7) & ~7) * raster->nOffsetY) >> 1;
        break;
    case 8:
        offset = (raster->nOffsetX << 2) + ((parent->width + 7) & ~7) * raster->nOffsetY;
        break;
    case 16:
        offset = ((raster->nOffsetX << 2) + ((parent->width + 3) & ~3) * raster->nOffsetY) << 1;
        break;
    case 32:
        offset = ((raster->nOffsetX << 2) + ((parent->width + 3) & ~3) * raster->nOffsetY) << 2;
        break;
    case 24:
    default:
        RWERRORCORE((E_RW_INVRASTERDEPTH));
        return;
    }

    GXCopyTex(rasterExt->texels + offset, _RwDlCopyClear);
    GXPixModeSync();
    GXSetCopyFilter(_RwDlRenderMode->aa, _RwDlRenderMode->sample_pattern, GX_TRUE,
                    _RwDlRenderMode->vfilter);
    if (rasterExt->texRegion != NULL) {
        GXInvalidateTexRegion(rasterExt->texRegion);
    } else {
        GXInvalidateTexAll();
    }
}

/* Waits for the queued frames to be shown, then gives the shown external frame buffer and the
 * one the next frame is copied to */
void RwGameCubeGetXFBs(void **shownFrameBuffer, void **nextFrameBuffer) {
    while (_RwDlFrameReadyOnToken == 1 || _RwDlFrameTokenNew != _RwDlFrameTokenCurrent) {
    }
    *shownFrameBuffer = _RwGCXFBDisp;
    *nextFrameBuffer = _RwGCXFBCopy;
}
