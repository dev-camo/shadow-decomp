/* RenderWare GameCube render states: the GX state set up when the device starts (including the 2D
 * immediate mode texture and a white raster), getting and setting render states through a cache of
 * the GX state, fog, blending and alpha testing. */
#include "rw/rpworld.h"
#include <dolphin/gx.h>
#include <string.h>

/* The render state cache */
RwGameCubeRenderState _RwDlStateCache;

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
    _RwDlStateCache.fogColor = 0;
    _RwDlStateCache.fogColorGX.r = 0;
    _RwDlStateCache.fogColorGX.g = 0;
    _RwDlStateCache.fogColorGX.b = 0;
    _RwDlStateCache.fogColorGX.a = 0;
    _RwDlStateCache.fogStart = 5.0f;
    _RwDlStateCache.fogEnd = 10.0f;
    _RwDlStateCache.fogNear = 0.05f;
    _RwDlStateCache.fogFar = 10.0f;
    _RwDlStateCache.fogEndSet = FALSE;
    _RwDlStateCache.zWriteEnable = TRUE;
    _RwDlStateCache.zTestEnable = TRUE;
    _RwDlStateCache.opaque = TRUE;
    _RwDlStateCache.srcBlend = rwBLENDSRCALPHA;
    _RwDlStateCache.destBlend = rwBLENDINVSRCALPHA;
    _RwDlStateCache.cullMode = rwCULLMODECULLBACK;
    _RwDlStateCache.zCompare = GX_LEQUAL;
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetZCompLoc(GX_TRUE);

    _RwDlStateCache.alphaComp0 = GX_GREATER;
    _RwDlStateCache.alphaRef0 = 0;
    _RwDlStateCache.alphaOp = GX_AOP_AND;
    _RwDlStateCache.alphaComp1 = GX_ALWAYS;
    _RwDlStateCache.alphaRef1 = 0;
    _RwDlStateCache.alphaCompareSet = FALSE;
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
RwBool _rwDlGetRenderState(RwRenderState state, void *value) {
    switch (state) {
    case rwRENDERSTATEFOGENABLE:
        *(RwInt32 *)value = _RwDlStateCache.fogEnable;
        return TRUE;
    case rwRENDERSTATEFOGTYPE:
        *(RwInt32 *)value = _RwDlStateCache.fogType;
        return TRUE;
    case rwRENDERSTATEFOGCOLOR:
        *(RwUInt32 *)value = _RwDlStateCache.fogColor;
        return TRUE;
    case rwRENDERSTATEFOGDENSITY:
        return FALSE;
    case rwRENDERSTATETEXTUREADDRESS:
        if (RwTextureGetAddressingU(_RwDlTexture) == RwTextureGetAddressingV(_RwDlTexture)) {
            *(RwInt32 *)value = RwTextureGetAddressingU(_RwDlTexture);
            return TRUE;
        }
        return FALSE;
    case rwRENDERSTATETEXTUREADDRESSU:
        *(RwInt32 *)value = RwTextureGetAddressingU(_RwDlTexture);
        return TRUE;
    case rwRENDERSTATETEXTUREADDRESSV:
        *(RwInt32 *)value = RwTextureGetAddressingV(_RwDlTexture);
        return TRUE;
    case rwRENDERSTATETEXTUREFILTER:
        *(RwInt32 *)value = RwTextureGetFilterMode(_RwDlTexture);
        return TRUE;
    case rwRENDERSTATETEXTURERASTER:
        *(RwRaster **)value = _RwDlTexture->raster;
        return TRUE;
    case rwRENDERSTATEZWRITEENABLE:
        *(RwInt32 *)value = _RwDlStateCache.zWriteEnable;
        return TRUE;
    case rwRENDERSTATEZTESTENABLE:
        *(RwInt32 *)value = _RwDlStateCache.zTestEnable;
        return TRUE;
    case rwRENDERSTATESRCBLEND:
        *(RwInt32 *)value = _RwDlStateCache.srcBlend;
        return TRUE;
    case rwRENDERSTATEDESTBLEND:
        *(RwInt32 *)value = _RwDlStateCache.destBlend;
        return TRUE;
    case rwRENDERSTATESHADEMODE:
        *(RwInt32 *)value = rwSHADEMODEGOURAUD;
        return TRUE;
    case rwRENDERSTATEBORDERCOLOR:
        return FALSE;
    case rwRENDERSTATETEXTUREPERSPECTIVE:
        *(RwInt32 *)value = TRUE;
        return TRUE;
    case rwRENDERSTATECULLMODE:
        *(RwInt32 *)value = _RwDlStateCache.cullMode;
        return TRUE;
    case rwRENDERSTATEALPHATESTFUNCTION:
        /* Only a single comparison is a RenderWare alpha test function */
        if (_RwDlStateCache.alphaOp == GX_AOP_AND && _RwDlStateCache.alphaComp1 == GX_ALWAYS) {
            *(RwInt32 *)value = _RwDlStateCache.alphaComp0 + 1;
        } else {
            *(RwInt32 *)value = 0;
        }
        return TRUE;
    case rwRENDERSTATEALPHATESTFUNCTIONREF:
        *(RwInt32 *)value = _RwDlStateCache.alphaRef0;
        return TRUE;
    }
    return FALSE;
}

/* Enables or disables fog; fog takes its range from the current camera */
RwBool _rwDlRenderStateFogEnable(RwBool enable) {
    if (enable) {
        if (!_RwDlStateCache.fogEnable) {
            RwCamera *camera = RwEngineInstance->curCamera;

            if (camera != NULL) {
                if (!_RwDlStateCache.fogEndSet) {
                    _RwDlStateCache.fogEnd = camera->farPlane;
                }
                _RwDlStateCache.fogStart = camera->fogPlane;
                _RwDlStateCache.fogNear = camera->nearPlane;
                _RwDlStateCache.fogFar = camera->farPlane;
            }
            GXSetFog(_RwDlFogConvTable[_RwDlStateCache.fogType], _RwDlStateCache.fogStart,
                     _RwDlStateCache.fogEnd, _RwDlStateCache.fogNear, _RwDlStateCache.fogFar,
                     _RwDlStateCache.fogColorGX);
            _RwDlStateCache.fogEnable = TRUE;
        }
    } else if (_RwDlStateCache.fogEnable) {
        GXSetFog(GX_FOG_NONE, 5.0f, 10.0f, 0.05f, 10.0f, _RwDlStateCache.fogColorGX);
        _RwDlStateCache.fogEnable = FALSE;
    }
    return TRUE;
}

/* Turns alpha testing off for opaque drawing, or back to the cached alpha compare */
void _rwDlRenderStateSetZCompLoc(RwBool opaque) {
    if (_RwDlStateCache.opaque != opaque) {
        if (opaque == TRUE) {
            GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        } else {
            GXSetAlphaCompare(_RwDlStateCache.alphaComp0, _RwDlStateCache.alphaRef0,
                              _RwDlStateCache.alphaOp, _RwDlStateCache.alphaComp1,
                              _RwDlStateCache.alphaRef1);
        }
        GXSetZCompLoc(opaque);
        _RwDlStateCache.opaque = opaque;
    }
}

/* Sets up the 2D immediate mode texture, testing alpha only when its raster has alpha */
void _rwDlTextureRasterFlush(void) {
    RwGameCubeRasterExt *rasterExt;

    if (_RwDlTexture->raster != NULL) {
        _rwDlTextureSet(_RwDlTexture, 0);
        rasterExt =
            RWPLUGINOFFSET(RwGameCubeRasterExt, _RwDlTexture->raster, _RwGameCubeRasterExtOffset);

        _rwDlRenderStateSetZCompLoc((rasterExt->flags & rwGAMECUBERASTERHASALPHA) ? FALSE : TRUE);
    }
}

/* Sets the GX blend mode for RenderWare's source and destination blend functions */
void _rwDlSetRenderStateSrcDestBlend(RwBlendFunction srcBlend, RwBlendFunction destBlend) {
    GXSetBlendMode(GX_BM_BLEND, _RwDlBlendConvTable[srcBlend], _RwDlBlendConvTable[destBlend],
                   GX_LO_CLEAR);
}

/* Sets the fog color from a packed ARGB color (inferred) */
static inline RwBool SetFogColor(RwUInt32 color) {
    if (color != _RwDlStateCache.fogColor) {
        RwCamera *camera = RwEngineInstance->curCamera;

        _RwDlStateCache.fogColorGX.a = color >> 24;
        _RwDlStateCache.fogColorGX.r = (color >> 16) & 0xFF;
        _RwDlStateCache.fogColorGX.g = (color >> 8) & 0xFF;
        _RwDlStateCache.fogColorGX.b = color;
        GXSetFog(_RwDlFogConvTable[_RwDlStateCache.fogType], camera->fogPlane, camera->farPlane,
                 camera->nearPlane, camera->farPlane, _RwDlStateCache.fogColorGX);
        _RwDlStateCache.fogColor = color;
    }
    return TRUE;
}

/* Sets the fog type; GX fog here is linear only (inferred) */
static inline RwBool SetFogType(RwFogType type) {
    if (type != _RwDlStateCache.fogType) {
        if (type != rwFOGTYPELINEAR) {
            return FALSE;
        } else {
            RwCamera *camera = RwEngineInstance->curCamera;

            GXSetFog(_RwDlFogConvTable[type], camera->fogPlane, camera->farPlane, camera->nearPlane,
                     camera->farPlane, _RwDlStateCache.fogColorGX);
            _RwDlStateCache.fogType = type;
        }
    }
    return TRUE;
}

/* Sets the 2D immediate mode texture's addressing; there is no border addressing (inferred) */
static inline RwBool SetTextureAddress(RwTextureAddressMode addressing) {
    if (addressing == rwTEXTUREADDRESSBORDER) {
        return FALSE;
    }
    RwTextureSetAddressing(_RwDlTexture, addressing);
    return TRUE;
}

/* Sets the 2D immediate mode texture's U addressing (inferred) */
static inline RwBool SetTextureAddressU(RwTextureAddressMode addressing) {
    if (addressing == rwTEXTUREADDRESSBORDER) {
        return FALSE;
    }
    RwTextureSetAddressingU(_RwDlTexture, addressing);
    return TRUE;
}

/* Sets the 2D immediate mode texture's V addressing (inferred) */
static inline RwBool SetTextureAddressV(RwTextureAddressMode addressing) {
    if (addressing == rwTEXTUREADDRESSBORDER) {
        return FALSE;
    }
    RwTextureSetAddressingV(_RwDlTexture, addressing);
    return TRUE;
}

/* Sets the source blend function; only those GX has as source factors (inferred) */
static inline RwBool SetSrcBlend(RwBlendFunction blend) {
    if (blend != _RwDlStateCache.srcBlend) {
        switch (blend) {
        case rwBLENDZERO:
        case rwBLENDONE:
        case rwBLENDSRCALPHA:
        case rwBLENDINVSRCALPHA:
        case rwBLENDDESTALPHA:
        case rwBLENDINVDESTALPHA:
        case rwBLENDDESTCOLOR:
        case rwBLENDINVDESTCOLOR:
            GXSetBlendMode(GX_BM_BLEND, _RwDlBlendConvTable[blend],
                           _RwDlBlendConvTable[_RwDlStateCache.destBlend], GX_LO_CLEAR);
            _RwDlStateCache.srcBlend = blend;
            break;
        case rwBLENDSRCALPHASAT:
        default:
            return FALSE;
        }
    }
    return TRUE;
}

/* Sets the destination blend function; only those GX has as destination factors (inferred) */
static inline RwBool SetDestBlend(RwBlendFunction blend) {
    if (blend != _RwDlStateCache.destBlend) {
        switch (blend) {
        case rwBLENDZERO:
        case rwBLENDONE:
        case rwBLENDSRCCOLOR:
        case rwBLENDINVSRCCOLOR:
        case rwBLENDSRCALPHA:
        case rwBLENDINVSRCALPHA:
        case rwBLENDDESTALPHA:
        case rwBLENDINVDESTALPHA:
            GXSetBlendMode(GX_BM_BLEND, _RwDlBlendConvTable[_RwDlStateCache.srcBlend],
                           _RwDlBlendConvTable[blend], GX_LO_CLEAR);
            _RwDlStateCache.destBlend = blend;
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
RwBool _rwDlSetRenderState(RwRenderState state, void *value) {
    RwInt32 intValue = (RwInt32)value;
    RwBool result = FALSE;

    switch (state) {
    case rwRENDERSTATEFOGENABLE:
        _rwDlRenderStateFogEnable(intValue);
        result = TRUE;
        break;
    case rwRENDERSTATEFOGCOLOR:
        result = SetFogColor(intValue);
        break;
    case rwRENDERSTATEFOGTYPE:
        result = SetFogType(intValue);
        break;
    case rwRENDERSTATEFOGDENSITY:
        result = FALSE;
        break;
    case rwRENDERSTATETEXTUREADDRESS:
        result = SetTextureAddress(intValue);
        break;
    case rwRENDERSTATETEXTUREADDRESSU:
        result = SetTextureAddressU(intValue);
        break;
    case rwRENDERSTATETEXTUREADDRESSV:
        result = SetTextureAddressV(intValue);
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
        result = SetSrcBlend(intValue);
        break;
    case rwRENDERSTATEDESTBLEND:
        result = SetDestBlend(intValue);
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
        if (_RwDlStateCache.alphaCompareSet) {
            /* Back to a single comparison */
            if (_RwDlStateCache.opaque != TRUE) {
                GXSetAlphaCompare(intValue - 1, _RwDlStateCache.alphaRef0, GX_AOP_AND, GX_ALWAYS,
                                  0);
            }
            _RwDlStateCache.alphaComp0 = intValue - 1;
            _RwDlStateCache.alphaOp = GX_AOP_AND;
            _RwDlStateCache.alphaComp1 = GX_ALWAYS;
            _RwDlStateCache.alphaRef1 = 0;
        } else {
            RwInt32 compare = intValue - 1;

            if (compare != _RwDlStateCache.alphaComp0) {
                if (_RwDlStateCache.opaque != TRUE) {
                    GXSetAlphaCompare(compare, _RwDlStateCache.alphaRef0, _RwDlStateCache.alphaOp,
                                      _RwDlStateCache.alphaComp1, _RwDlStateCache.alphaRef1);
                }
                _RwDlStateCache.alphaComp0 = compare;
            }
        }
        result = TRUE;
        break;
    case rwRENDERSTATEALPHATESTFUNCTIONREF:
        if (intValue != _RwDlStateCache.alphaRef0) {
            if (_RwDlStateCache.opaque != TRUE) {
                GXSetAlphaCompare(_RwDlStateCache.alphaComp0, intValue, _RwDlStateCache.alphaOp,
                                  _RwDlStateCache.alphaComp1, _RwDlStateCache.alphaRef1);
            }
            _RwDlStateCache.alphaRef0 = intValue;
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
    if (_RwDlStateCache.opaque != TRUE) {
        GXSetAlphaCompare(_RwDlStateCache.alphaComp0, _RwDlStateCache.alphaRef0,
                          _RwDlStateCache.alphaOp, _RwDlStateCache.alphaComp1,
                          _RwDlStateCache.alphaRef1);
    }
    _RwDlStateCache.alphaComp0 = comp0;
    _RwDlStateCache.alphaRef0 = ref0;
    _RwDlStateCache.alphaOp = op;
    _RwDlStateCache.alphaComp1 = comp1;
    _RwDlStateCache.alphaRef1 = ref1;
    _RwDlStateCache.alphaCompareSet = TRUE;
}
