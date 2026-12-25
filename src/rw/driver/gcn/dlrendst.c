/* RenderWare GameCube render states: the GX state set up when the device starts (including the 2D
 * immediate mode texture and a white raster), getting and setting render states through a cache of
 * the GX state, fog, blending and alpha testing. */
#include "rw/rpworld.h"
#include <dolphin/gx.h>
#include <string.h>

/* The render state cache */
_rwDlStateCache _RwDlStateCache;

/* The texture 2D immediate mode draws with and a white 4x4 raster (inferred use); declared in
 * reverse address order, as .sbss is laid out */
RwTexture *_RwDlTexture;
RwRaster *_RwDlRasterWhite;

/* The GX fog type of each RenderWare fog type */
static GXFogType _RwDlFogConvTable[4] = {GX_FOG_NONE, GX_FOG_LIN, GX_FOG_EXP, GX_FOG_EXP2};

/* The GX blend factor of each RenderWare blend function */
static GXBlendFactor _RwDlBlendConvTable[12] = {
    GX_BL_ZERO,        GX_BL_ZERO,     GX_BL_ONE,         GX_BL_SRCCLR,
    GX_BL_INVSRCCLR,   GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_BL_DSTALPHA,
    GX_BL_INVDSTALPHA, GX_BL_SRCCLR,   GX_BL_INVSRCCLR,   GX_BL_ZERO,
};

/* Finishes starting the device: the initial GX state and its cache, the 2D immediate mode texture
 * and a white raster */
void _rwDlRenderStateOpen(void) {
    GXColor white = {255, 255, 255, 255};

    _RwDlStateCache.fogEnable = FALSE;
    _RwDlStateCache.fogType = rwFOGTYPELINEAR;
    _RwDlStateCache.packedFogColor = 0;
    _RwDlStateCache.fogColor.red = 0;
    _RwDlStateCache.fogColor.green = 0;
    _RwDlStateCache.fogColor.blue = 0;
    _RwDlStateCache.fogColor.alpha = 0;
    _RwDlStateCache.nearFogPlane = 5.0f;
    _RwDlStateCache.farFogPlane = 10.0f;
    _RwDlStateCache.nearPlane = 0.05f;
    _RwDlStateCache.farPlane = 10.0f;
    _RwDlStateCache.userFarFogPlane = FALSE;
    _RwDlStateCache.zWriteEnable = TRUE;
    _RwDlStateCache.zTestEnable = TRUE;
    _RwDlStateCache.zBeforeTex = TRUE;
    _RwDlStateCache.srcBlend = rwBLENDSRCALPHA;
    _RwDlStateCache.dstBlend = rwBLENDINVSRCALPHA;
    _RwDlStateCache.cullMode = rwCULLMODECULLBACK;
    _RwDlStateCache.zCompare = GX_LEQUAL;
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetZCompLoc(GX_TRUE);

    _RwDlStateCache.comp0 = GX_GREATER;
    _RwDlStateCache.ref0 = 0;
    _RwDlStateCache.op = GX_AOP_AND;
    _RwDlStateCache.comp1 = GX_ALWAYS;
    _RwDlStateCache.ref1 = 0;
    _RwDlStateCache.userDefined = FALSE;
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    GXSetCullMode(GX_CULL_FRONT);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);

    GXSetChanCtrl(GX_ALPHA0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE,
                  GX_AF_NONE);
    GXSetChanCtrl(GX_ALPHA1, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE,
                  GX_AF_NONE);
    GXSetChanCtrl(GX_COLOR0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE,
                  GX_AF_NONE);
    GXSetChanCtrl(GX_COLOR1, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE,
                  GX_AF_NONE);
    GXSetChanMatColor(GX_ALPHA0, white);
    GXSetChanMatColor(GX_ALPHA1, white);
    GXSetChanMatColor(GX_COLOR0, white);
    GXSetChanMatColor(GX_COLOR1, white);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_TRUE);
    GXSetCopyClear(white, 0xFFFFFF);
    GXSetCurrentMtx(GX_PNMTX0);
    _rwDlTextureCacheInit();

    _RwDlTexture = RwTextureCreate(NULL);
    RwTextureSetFilterMode(_RwDlTexture, rwFILTERLINEAR);
    RwTextureSetAddressing(_RwDlTexture, rwTEXTUREADDRESSWRAP);
    _RwDlRasterWhite = RwRasterCreate(4, 4, 16, rwRASTERTYPETEXTURE | rwRASTERFORMAT565);
    memset(RwRasterLock(_RwDlRasterWhite, 0, rwRASTERLOCKWRITE | rwRASTERLOCKRAW), 0xFF, 32);
    RwRasterUnlock(_RwDlRasterWhite);
}

/* Starts stopping the device: destroys the white raster and the 2D immediate mode texture */
void _rwDlRenderStateClose(void) {
    RwRasterDestroy(_RwDlRasterWhite);
    _RwDlRasterWhite = NULL;
    RwTextureSetRaster(_RwDlTexture, NULL);
    RwTextureDestroy(_RwDlTexture);
    _RwDlTexture = NULL;
}

/* Gets a render state */
RwBool _rwDlGetRenderState(RwRenderState state, void *param) {
    switch (state) {
    case rwRENDERSTATEFOGENABLE:
        *(RwInt32 *)param = _RwDlStateCache.fogEnable;
        return TRUE;
    case rwRENDERSTATEFOGTYPE:
        *(RwInt32 *)param = _RwDlStateCache.fogType;
        return TRUE;
    case rwRENDERSTATEFOGCOLOR:
        *(RwUInt32 *)param = _RwDlStateCache.packedFogColor;
        return TRUE;
    case rwRENDERSTATEFOGDENSITY:
        return FALSE;
    case rwRENDERSTATETEXTUREADDRESS:
        if (RwTextureGetAddressingU(_RwDlTexture) == RwTextureGetAddressingV(_RwDlTexture)) {
            *(RwInt32 *)param = RwTextureGetAddressingU(_RwDlTexture);
            return TRUE;
        }
        return FALSE;
    case rwRENDERSTATETEXTUREADDRESSU:
        *(RwInt32 *)param = RwTextureGetAddressingU(_RwDlTexture);
        return TRUE;
    case rwRENDERSTATETEXTUREADDRESSV:
        *(RwInt32 *)param = RwTextureGetAddressingV(_RwDlTexture);
        return TRUE;
    case rwRENDERSTATETEXTUREFILTER:
        *(RwInt32 *)param = RwTextureGetFilterMode(_RwDlTexture);
        return TRUE;
    case rwRENDERSTATETEXTURERASTER:
        *(RwRaster **)param = _RwDlTexture->raster;
        return TRUE;
    case rwRENDERSTATEZWRITEENABLE:
        *(RwInt32 *)param = _RwDlStateCache.zWriteEnable;
        return TRUE;
    case rwRENDERSTATEZTESTENABLE:
        *(RwInt32 *)param = _RwDlStateCache.zTestEnable;
        return TRUE;
    case rwRENDERSTATESRCBLEND:
        *(RwInt32 *)param = _RwDlStateCache.srcBlend;
        return TRUE;
    case rwRENDERSTATEDESTBLEND:
        *(RwInt32 *)param = _RwDlStateCache.dstBlend;
        return TRUE;
    case rwRENDERSTATESHADEMODE:
        *(RwInt32 *)param = rwSHADEMODEGOURAUD;
        return TRUE;
    case rwRENDERSTATEBORDERCOLOR:
        return FALSE;
    case rwRENDERSTATETEXTUREPERSPECTIVE:
        *(RwInt32 *)param = TRUE;
        return TRUE;
    case rwRENDERSTATECULLMODE:
        *(RwInt32 *)param = _RwDlStateCache.cullMode;
        return TRUE;
    case rwRENDERSTATEALPHATESTFUNCTION:
        /* Only a single comparison is a RenderWare alpha test function */
        if (_RwDlStateCache.op == GX_AOP_AND && _RwDlStateCache.comp1 == GX_ALWAYS) {
            *(RwInt32 *)param = _RwDlStateCache.comp0 + 1;
        } else {
            *(RwInt32 *)param = 0;
        }
        return TRUE;
    case rwRENDERSTATEALPHATESTFUNCTIONREF:
        *(RwInt32 *)param = _RwDlStateCache.ref0;
        return TRUE;
    }
    return FALSE;
}

/* Enables or disables fog; fog takes its range from the current camera */
RwBool _rwDlRenderStateFogEnable(RwBool fog) {
    if (fog) {
        if (!_RwDlStateCache.fogEnable) {
            RwCamera *camera = RwEngineInstance->curCamera;

            if (camera != NULL) {
                if (!_RwDlStateCache.userFarFogPlane) {
                    _RwDlStateCache.farFogPlane = camera->farPlane;
                }
                _RwDlStateCache.nearFogPlane = camera->fogPlane;
                _RwDlStateCache.nearPlane = camera->nearPlane;
                _RwDlStateCache.farPlane = camera->farPlane;
            }
            GXSetFog(_RwDlFogConvTable[_RwDlStateCache.fogType], _RwDlStateCache.nearFogPlane,
                     _RwDlStateCache.farFogPlane, _RwDlStateCache.nearPlane,
                     _RwDlStateCache.farPlane, *(GXColor *)&_RwDlStateCache.fogColor);
            _RwDlStateCache.fogEnable = TRUE;
        }
    } else if (_RwDlStateCache.fogEnable) {
        GXSetFog(GX_FOG_NONE, 5.0f, 10.0f, 0.05f, 10.0f, *(GXColor *)&_RwDlStateCache.fogColor);
        _RwDlStateCache.fogEnable = FALSE;
    }
    return TRUE;
}

/* Turns alpha testing off for opaque drawing, or back to the cached alpha compare */
void _rwDlRenderStateSetZCompLoc(RwBool zBeforeTex) {
    if (_RwDlStateCache.zBeforeTex != zBeforeTex) {
        if (zBeforeTex == TRUE) {
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        } else {
            GXSetAlphaCompare(_RwDlStateCache.comp0, _RwDlStateCache.ref0, _RwDlStateCache.op,
                              _RwDlStateCache.comp1, _RwDlStateCache.ref1);
        }
        GXSetZCompLoc(zBeforeTex);
        _RwDlStateCache.zBeforeTex = zBeforeTex;
    }
}

/* Sets up the 2D immediate mode texture, testing alpha only when its raster has alpha */
void _rwDlTextureRasterFlush(void) {
    RwGameCubeRasterExtension *rasExt;

    if (_RwDlTexture->raster != NULL) {
        _rwDlTextureSet(_RwDlTexture, 0);
        rasExt = RWPLUGINOFFSET(RwGameCubeRasterExtension, _RwDlTexture->raster,
                                _RwGameCubeRasterExtOffset);

        _rwDlRenderStateSetZCompLoc((rasExt->flags & rwGAMECUBERASTERHASALPHA) ? FALSE : TRUE);
    }
}

/* Sets the GX blend mode for RenderWare's source and destination blend functions */
void _rwDlSetRenderStateSrcDestBlend(RwBlendFunction srcBlend, RwBlendFunction dstBlend) {
    GXSetBlendMode(GX_BM_BLEND, _RwDlBlendConvTable[srcBlend], _RwDlBlendConvTable[dstBlend],
                   GX_LO_CLEAR);
}

/* Sets the fog color from a packed ARGB color */
static inline RwBool _rwDlRenderStateFogColor(RwUInt32 fogColor) {
    if (fogColor != _RwDlStateCache.packedFogColor) {
        RwCamera *camera = RwEngineInstance->curCamera;

        _RwDlStateCache.fogColor.alpha = fogColor >> 24;
        _RwDlStateCache.fogColor.red = (fogColor >> 16) & 0xFF;
        _RwDlStateCache.fogColor.green = (fogColor >> 8) & 0xFF;
        _RwDlStateCache.fogColor.blue = fogColor;
        GXSetFog(_RwDlFogConvTable[_RwDlStateCache.fogType], camera->fogPlane, camera->farPlane,
                 camera->nearPlane, camera->farPlane, *(GXColor *)&_RwDlStateCache.fogColor);
        _RwDlStateCache.packedFogColor = fogColor;
    }
    return TRUE;
}

/* Sets the fog type; GX fog here is linear only */
static inline RwBool _rwDlRenderStateFogType(RwFogType fogType) {
    if (fogType != _RwDlStateCache.fogType) {
        if (fogType != rwFOGTYPELINEAR) {
            return FALSE;
        } else {
            RwCamera *camera = RwEngineInstance->curCamera;

            GXSetFog(_RwDlFogConvTable[fogType], camera->fogPlane, camera->farPlane,
                     camera->nearPlane, camera->farPlane, *(GXColor *)&_RwDlStateCache.fogColor);
            _RwDlStateCache.fogType = fogType;
        }
    }
    return TRUE;
}

/* Sets the 2D immediate mode texture's addressing; there is no border addressing */
static inline RwBool _rwDlRenderStateTextureAddress(RwTextureAddressMode addressMode) {
    if (addressMode == rwTEXTUREADDRESSBORDER) {
        return FALSE;
    }
    RwTextureSetAddressing(_RwDlTexture, addressMode);
    return TRUE;
}

/* Sets the 2D immediate mode texture's U addressing */
static inline RwBool _rwDlRenderStateTextureAddressU(RwTextureAddressMode addressMode) {
    if (addressMode == rwTEXTUREADDRESSBORDER) {
        return FALSE;
    }
    RwTextureSetAddressingU(_RwDlTexture, addressMode);
    return TRUE;
}

/* Sets the 2D immediate mode texture's V addressing */
static inline RwBool _rwDlRenderStateTextureAddressV(RwTextureAddressMode addressMode) {
    if (addressMode == rwTEXTUREADDRESSBORDER) {
        return FALSE;
    }
    RwTextureSetAddressingV(_RwDlTexture, addressMode);
    return TRUE;
}

/* Sets the source blend function; only those GX has as source factors */
static inline RwBool _rwDlRenderStateSrcBlend(RwBlendFunction srcBlend) {
    if (srcBlend != _RwDlStateCache.srcBlend) {
        switch (srcBlend) {
        case rwBLENDZERO:
        case rwBLENDONE:
        case rwBLENDSRCALPHA:
        case rwBLENDINVSRCALPHA:
        case rwBLENDDESTALPHA:
        case rwBLENDINVDESTALPHA:
        case rwBLENDDESTCOLOR:
        case rwBLENDINVDESTCOLOR:
            GXSetBlendMode(GX_BM_BLEND, _RwDlBlendConvTable[srcBlend],
                           _RwDlBlendConvTable[_RwDlStateCache.dstBlend], GX_LO_CLEAR);
            _RwDlStateCache.srcBlend = srcBlend;
            break;
        case rwBLENDSRCALPHASAT:
        default:
            return FALSE;
        }
    }
    return TRUE;
}

/* Sets the destination blend function; only those GX has as destination factors */
static inline RwBool _rwDlRenderStateDstBlend(RwBlendFunction dstBlend) {
    if (dstBlend != _RwDlStateCache.dstBlend) {
        switch (dstBlend) {
        case rwBLENDZERO:
        case rwBLENDONE:
        case rwBLENDSRCCOLOR:
        case rwBLENDINVSRCCOLOR:
        case rwBLENDSRCALPHA:
        case rwBLENDINVSRCALPHA:
        case rwBLENDDESTALPHA:
        case rwBLENDINVDESTALPHA:
            GXSetBlendMode(GX_BM_BLEND, _RwDlBlendConvTable[_RwDlStateCache.srcBlend],
                           _RwDlBlendConvTable[dstBlend], GX_LO_CLEAR);
            _RwDlStateCache.dstBlend = dstBlend;
            break;
        case rwBLENDDESTCOLOR:
        case rwBLENDINVDESTCOLOR:
        default:
            return FALSE;
        }
    }
    return TRUE;
}

/* Sets a render state */
RwBool _rwDlSetRenderState(RwRenderState state, void *param) {
    RwInt32 intValue = (RwInt32)param;
    RwBool result = FALSE;

    switch (state) {
    case rwRENDERSTATEFOGENABLE:
        _rwDlRenderStateFogEnable(intValue);
        result = TRUE;
        break;
    case rwRENDERSTATEFOGCOLOR:
        result = _rwDlRenderStateFogColor(intValue);
        break;
    case rwRENDERSTATEFOGTYPE:
        result = _rwDlRenderStateFogType(intValue);
        break;
    case rwRENDERSTATEFOGDENSITY:
        result = FALSE;
        break;
    case rwRENDERSTATETEXTUREADDRESS:
        result = _rwDlRenderStateTextureAddress(intValue);
        break;
    case rwRENDERSTATETEXTUREADDRESSU:
        result = _rwDlRenderStateTextureAddressU(intValue);
        break;
    case rwRENDERSTATETEXTUREADDRESSV:
        result = _rwDlRenderStateTextureAddressV(intValue);
        break;
    case rwRENDERSTATETEXTUREFILTER:
        RwTextureSetFilterMode(_RwDlTexture, intValue);
        result = TRUE;
        break;
    case rwRENDERSTATETEXTURERASTER:
        if ((RwRaster *)intValue != _RwDlTexture->raster) {
            _rwDlTextureSetRaster(_RwDlTexture, (RwRaster *)intValue, 0);
        }
        result = TRUE;
        break;
    case rwRENDERSTATEZWRITEENABLE:
        if (intValue) {
            if (!_RwDlStateCache.zWriteEnable) {
                GXSetZMode(GX_TRUE, _RwDlStateCache.zCompare, GX_TRUE);
                _RwDlStateCache.zWriteEnable = TRUE;
            }
        } else if (_RwDlStateCache.zWriteEnable) {
            GXSetZMode(GX_TRUE, _RwDlStateCache.zCompare, GX_FALSE);
            _RwDlStateCache.zWriteEnable = FALSE;
        }
        result = TRUE;
        break;
    case rwRENDERSTATEZTESTENABLE:
        if (intValue) {
            if (!_RwDlStateCache.zTestEnable) {
                GXSetZMode(GX_TRUE, GX_LEQUAL, _RwDlStateCache.zWriteEnable);
                _RwDlStateCache.zCompare = GX_LEQUAL;
                _RwDlStateCache.zTestEnable = TRUE;
            }
        } else if (_RwDlStateCache.zTestEnable) {
            GXSetZMode(GX_TRUE, GX_ALWAYS, _RwDlStateCache.zWriteEnable);
            _RwDlStateCache.zCompare = GX_ALWAYS;
            _RwDlStateCache.zTestEnable = FALSE;
        }
        result = TRUE;
        break;
    case rwRENDERSTATESRCBLEND:
        result = _rwDlRenderStateSrcBlend(intValue);
        break;
    case rwRENDERSTATEDESTBLEND:
        result = _rwDlRenderStateDstBlend(intValue);
        break;
    case rwRENDERSTATESHADEMODE:
        result = intValue == rwSHADEMODEGOURAUD;
        break;
    case rwRENDERSTATEBORDERCOLOR:
        result = FALSE;
        break;
    case rwRENDERSTATETEXTUREPERSPECTIVE:
        result = intValue;
        break;
    case rwRENDERSTATECULLMODE:
        if (intValue != _RwDlStateCache.cullMode) {
            GXSetCullMode(intValue - 1);
            _RwDlStateCache.cullMode = intValue;
        }
        result = TRUE;
        break;
    case rwRENDERSTATEALPHATESTFUNCTION:
        if (_RwDlStateCache.userDefined) {
            /* Back to a single comparison */
            if (_RwDlStateCache.zBeforeTex != TRUE) {
                GXSetAlphaCompare(intValue - 1, _RwDlStateCache.ref0, GX_AOP_AND, GX_ALWAYS, 0);
            }
            _RwDlStateCache.comp0 = intValue - 1;
            _RwDlStateCache.op = GX_AOP_AND;
            _RwDlStateCache.comp1 = GX_ALWAYS;
            _RwDlStateCache.ref1 = 0;
        } else {
            RwInt32 compare = intValue - 1;

            if (compare != _RwDlStateCache.comp0) {
                if (_RwDlStateCache.zBeforeTex != TRUE) {
                    GXSetAlphaCompare(compare, _RwDlStateCache.ref0, _RwDlStateCache.op,
                                      _RwDlStateCache.comp1, _RwDlStateCache.ref1);
                }
                _RwDlStateCache.comp0 = compare;
            }
        }
        result = TRUE;
        break;
    case rwRENDERSTATEALPHATESTFUNCTIONREF:
        if (intValue != _RwDlStateCache.ref0) {
            if (_RwDlStateCache.zBeforeTex != TRUE) {
                GXSetAlphaCompare(_RwDlStateCache.comp0, intValue, _RwDlStateCache.op,
                                  _RwDlStateCache.comp1, _RwDlStateCache.ref1);
            }
            _RwDlStateCache.ref0 = intValue;
        }
        result = TRUE;
        break;
    }
    return result;
}

/* Sets the alpha compare directly; the GX state keeps the previous compare until the next change
 * (as in the original) */
void RwGameCubeSetAlphaCompare(RwInt32 comp0, RwUInt8 ref0, RwInt32 op, RwInt32 comp1,
                               RwUInt8 ref1) {
    if (_RwDlStateCache.zBeforeTex != TRUE) {
        GXSetAlphaCompare(_RwDlStateCache.comp0, _RwDlStateCache.ref0, _RwDlStateCache.op,
                          _RwDlStateCache.comp1, _RwDlStateCache.ref1);
    }
    _RwDlStateCache.comp0 = comp0;
    _RwDlStateCache.ref0 = ref0;
    _RwDlStateCache.op = op;
    _RwDlStateCache.comp1 = comp1;
    _RwDlStateCache.ref1 = ref1;
    _RwDlStateCache.userDefined = TRUE;
}
