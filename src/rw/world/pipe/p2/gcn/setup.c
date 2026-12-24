/* RenderWare GameCube render state: setting a mesh's material colour through the GX channel or TEV
 * colours, and choosing the GX channels, TEV stages and material colour callback of a render
 * mesh. */
#include "rw/rpworld.h"
#include <dolphin/gx.h>

/* opaque white and opaque black */
static const GXColor OpaqueWhite = {255, 255, 255, 255};
static const GXColor OpaqueBlack = {0, 0, 0, 255};

/* Material colour callbacks: they receive the mesh's ambient colour, the material colour and the
 * material's ambient coefficient */

/* the material colour in TEV register 0, and the material colour scaled by the ambient light in
 * TEV register 1 */
static void MatFunc1(RwRGBAReal *ambientColor, RwRGBA *materialColor, RwReal ambientCoef) {
    GXColor ambMatColor;

    ambMatColor.r = materialColor->red * (ambientColor->red * ambientCoef);
    ambMatColor.g = materialColor->green * (ambientColor->green * ambientCoef);
    ambMatColor.b = materialColor->blue * (ambientColor->blue * ambientCoef);
    ambMatColor.a = 0;
    GXSetTevColor(GX_TEVREG0, *(GXColor *)materialColor);
    GXSetTevColor(GX_TEVREG1, ambMatColor);
}

/* the ambient light in TEV register 1 */
static void MatFunc2(RwRGBAReal *ambientColor, RwRGBA *color, RwReal ambientCoef) {
    GXColor ambColor;
    RwReal ambCoef = 255.0f * ambientCoef;

    ambColor.r = ambientColor->red * ambCoef;
    ambColor.g = ambientColor->green * ambCoef;
    ambColor.b = ambientColor->blue * ambCoef;
    ambColor.a = 0;
    GXSetTevColor(GX_TEVREG1, ambColor);
}

/* the ambient light as the channel ambient colour */
static void MatFunc3(RwRGBAReal *ambientColor, RwRGBA *color, RwReal ambientCoef) {
    GXColor ambColor;
    RwReal ambCoef = 255.0f * ambientCoef;

    ambColor.r = ambientColor->red * ambCoef;
    ambColor.g = ambientColor->green * ambCoef;
    ambColor.b = ambientColor->blue * ambCoef;
    ambColor.a = 0;
    GXSetChanAmbColor(GX_COLOR0, ambColor);
}

/* the material colour as the channel material colour, and the ambient light as the channel
 * ambient colour */
static void MatFunc4(RwRGBAReal *ambientColor, RwRGBA *materialColor, RwReal ambientCoef) {
    GXColor ambColor;
    RwReal ambCoef = 255.0f * ambientCoef;

    ambColor.r = ambientColor->red * ambCoef;
    ambColor.g = ambientColor->green * ambCoef;
    ambColor.b = ambientColor->blue * ambCoef;
    ambColor.a = 0;
    GXSetChanMatColor(GX_COLOR0A0, *(GXColor *)materialColor);
    GXSetChanAmbColor(GX_COLOR0, ambColor);
}

/* the material colour as the channel material colour */
static void MatFunc5(RwRGBAReal *ambient, RwRGBA *materialColor, RwReal ambientCoef) {
    GXSetChanMatColor(GX_COLOR0A0, *(GXColor *)materialColor);
}

/* the ambient light as the channel material colour */
static void MatFunc6(RwRGBAReal *ambientColor, RwRGBA *color, RwReal ambientCoef) {
    GXColor ambColor;
    RwReal ambCoef = 255.0f * ambientCoef;

    ambColor.r = ambientColor->red * ambCoef;
    ambColor.g = ambientColor->green * ambCoef;
    ambColor.b = ambientColor->blue * ambCoef;
    ambColor.a = 0;
    GXSetChanMatColor(GX_COLOR0, ambColor);
}

/* Sets up the GX colour channels and TEV stages for a mesh with the geometry flags, the hardware
 * lights in lightMask, whether it has ambient light and whether its prelit colours have alpha.
 * Returns the callback that sets each material's colour, or NULL. */
RpGameCubeMaterialColorCallBack _rwDlObjectRenderSetup(RwUInt32 flags, RwUInt32 lightMask,
                                                       RwBool ambient, RwBool prelightAlpha) {
    RpGameCubeMaterialColorCallBack matFunc = NULL;
    GXBool chanLightingColEnable;
    GXBool chanLightingAlpEnable;
    GXColorSrc chanMatColSrc;
    GXColorSrc chanMatAlpSrc;
    GXColorSrc chanAmbColSrc;
    GXColorSrc chanAmbAlpSrc;
    RwUInt8 numTevStages;

    if (flags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) {
        if ((flags & rpGEOMETRYPRELIT) && ambient == TRUE) {
            if (lightMask != 0) {
                if (flags & rpGEOMETRYMODULATEMATERIALCOLOR) {
                    matFunc = MatFunc1;
                } else {
                    GXSetTevColor(GX_TEVREG0, OpaqueWhite);
                    matFunc = MatFunc2;
                }
                chanMatColSrc = GX_SRC_REG;
                chanMatAlpSrc = GX_SRC_REG;
                GXSetChanMatColor(GX_COLOR0A0, OpaqueWhite);
                chanLightingColEnable = GX_TRUE;
                chanAmbColSrc = GX_SRC_VTX;
                if (prelightAlpha == TRUE) {
                    chanAmbAlpSrc = GX_SRC_VTX;
                    chanLightingAlpEnable = GX_TRUE;
                } else {
                    chanAmbAlpSrc = GX_SRC_REG;
                    GXSetChanAmbColor(GX_ALPHA0, OpaqueBlack);
                    chanLightingAlpEnable = GX_FALSE;
                }
            } else {
                if (flags & rpGEOMETRYMODULATEMATERIALCOLOR) {
                    matFunc = MatFunc1;
                } else {
                    GXSetTevColor(GX_TEVREG0, OpaqueWhite);
                    matFunc = MatFunc2;
                }
                chanAmbColSrc = GX_SRC_REG;
                chanAmbAlpSrc = GX_SRC_REG;
                chanMatColSrc = GX_SRC_VTX;
                if (prelightAlpha == TRUE) {
                    chanMatAlpSrc = GX_SRC_VTX;
                } else {
                    chanMatAlpSrc = GX_SRC_REG;
                    GXSetChanMatColor(GX_ALPHA0, OpaqueBlack);
                }
                chanLightingColEnable = GX_FALSE;
                chanLightingAlpEnable = GX_FALSE;
            }
            /* the vertex colour lit by the light colour, plus the ambient light */
            numTevStages = 2;
            GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_RASC, GX_CC_C0, GX_CC_C1);
            GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_RASA, GX_CA_A0, GX_CA_A1);
        } else {
            if (lightMask != 0) {
                if (flags & rpGEOMETRYMODULATEMATERIALCOLOR) {
                    chanMatColSrc = GX_SRC_REG;
                    chanMatAlpSrc = GX_SRC_REG;
                    chanLightingColEnable = GX_TRUE;
                    if (flags & rpGEOMETRYPRELIT) {
                        chanAmbColSrc = GX_SRC_VTX;
                        if (prelightAlpha == TRUE) {
                            chanAmbAlpSrc = GX_SRC_VTX;
                            chanLightingAlpEnable = GX_TRUE;
                        } else {
                            chanAmbAlpSrc = GX_SRC_REG;
                            GXSetChanAmbColor(GX_ALPHA0, OpaqueBlack);
                            chanLightingAlpEnable = GX_FALSE;
                        }
                        matFunc = MatFunc5;
                    } else {
                        chanAmbColSrc = GX_SRC_REG;
                        chanAmbAlpSrc = GX_SRC_REG;
                        chanLightingAlpEnable = GX_FALSE;
                        GXSetChanAmbColor(GX_ALPHA0, OpaqueBlack);
                        matFunc = MatFunc4;
                    }
                } else {
                    chanMatColSrc = GX_SRC_REG;
                    chanMatAlpSrc = GX_SRC_REG;
                    GXSetChanMatColor(GX_COLOR0A0, OpaqueWhite);
                    chanLightingColEnable = GX_TRUE;
                    if (flags & rpGEOMETRYPRELIT) {
                        chanAmbColSrc = GX_SRC_VTX;
                        if (prelightAlpha == TRUE) {
                            chanAmbAlpSrc = GX_SRC_VTX;
                            chanLightingAlpEnable = GX_TRUE;
                        } else {
                            chanAmbAlpSrc = GX_SRC_REG;
                            chanLightingAlpEnable = GX_FALSE;
                        }
                    } else {
                        chanAmbColSrc = GX_SRC_REG;
                        chanAmbAlpSrc = GX_SRC_REG;
                        matFunc = MatFunc3;
                        chanLightingAlpEnable = GX_FALSE;
                    }
                }
            } else if (flags & rpGEOMETRYMODULATEMATERIALCOLOR) {
                chanMatColSrc = GX_SRC_REG;
                chanMatAlpSrc = GX_SRC_REG;
                chanLightingColEnable = GX_TRUE;
                if (flags & rpGEOMETRYPRELIT) {
                    chanAmbColSrc = GX_SRC_VTX;
                    if (prelightAlpha == TRUE) {
                        chanAmbAlpSrc = GX_SRC_VTX;
                        chanLightingAlpEnable = GX_TRUE;
                    } else {
                        chanAmbAlpSrc = GX_SRC_REG;
                        GXSetChanAmbColor(GX_ALPHA0, OpaqueBlack);
                        chanLightingAlpEnable = GX_FALSE;
                    }
                    matFunc = MatFunc5;
                } else {
                    chanAmbColSrc = GX_SRC_REG;
                    chanAmbAlpSrc = GX_SRC_REG;
                    chanLightingAlpEnable = GX_FALSE;
                    GXSetChanAmbColor(GX_ALPHA0, OpaqueBlack);
                    matFunc = MatFunc4;
                }
            } else {
                if (flags & rpGEOMETRYPRELIT) {
                    chanMatColSrc = GX_SRC_VTX;
                    if (prelightAlpha == TRUE) {
                        chanMatAlpSrc = GX_SRC_VTX;
                    } else {
                        chanMatAlpSrc = GX_SRC_REG;
                        GXSetChanMatColor(GX_ALPHA0, OpaqueBlack);
                    }
                } else {
                    chanMatColSrc = GX_SRC_REG;
                    chanMatAlpSrc = GX_SRC_REG;
                    GXSetChanMatColor(GX_ALPHA0, OpaqueBlack);
                    matFunc = MatFunc6;
                }
                chanLightingColEnable = GX_FALSE;
                chanLightingAlpEnable = GX_FALSE;
                chanAmbColSrc = GX_SRC_REG;
                chanAmbAlpSrc = GX_SRC_REG;
            }
            /* the lit colour modulates the texture */
            numTevStages = 1;
            GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_ZERO);
            GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_RASA, GX_CA_TEXA, GX_CA_ZERO);
        }
    } else {
        if (lightMask != 0) {
            chanMatColSrc = GX_SRC_REG;
            chanMatAlpSrc = GX_SRC_REG;
            GXSetChanMatColor(GX_COLOR0A0, OpaqueWhite);
            chanLightingColEnable = GX_TRUE;
            if (flags & rpGEOMETRYPRELIT) {
                chanAmbColSrc = GX_SRC_VTX;
                if (prelightAlpha == TRUE) {
                    chanAmbAlpSrc = GX_SRC_VTX;
                    chanLightingAlpEnable = GX_TRUE;
                } else {
                    chanAmbAlpSrc = GX_SRC_REG;
                    chanLightingAlpEnable = GX_FALSE;
                }
            } else {
                chanAmbColSrc = GX_SRC_REG;
                chanAmbAlpSrc = GX_SRC_REG;
                chanLightingAlpEnable = GX_FALSE;
                GXSetChanAmbColor(GX_COLOR0A0, OpaqueBlack);
            }
        } else {
            if (flags & rpGEOMETRYPRELIT) {
                chanMatColSrc = GX_SRC_VTX;
                if (prelightAlpha == TRUE) {
                    chanMatAlpSrc = GX_SRC_VTX;
                } else {
                    chanMatAlpSrc = GX_SRC_REG;
                    GXSetChanMatColor(GX_ALPHA0, OpaqueBlack);
                }
            } else {
                chanMatColSrc = GX_SRC_REG;
                chanMatAlpSrc = GX_SRC_REG;
                GXSetChanMatColor(GX_COLOR0A0, OpaqueBlack);
            }
            chanAmbColSrc = GX_SRC_REG;
            chanAmbAlpSrc = GX_SRC_REG;
            chanLightingColEnable = GX_FALSE;
            chanLightingAlpEnable = GX_FALSE;
        }
        numTevStages = 1;
        if (flags & rpGEOMETRYMODULATEMATERIALCOLOR) {
            matFunc = MatFunc1;
        } else {
            GXSetTevColor(GX_TEVREG0, OpaqueWhite);
            matFunc = MatFunc2;
        }
        /* the lit colour times the material colour, plus the ambient light */
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_RASC, GX_CC_C0, GX_CC_C1);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_RASA, GX_CA_A0, GX_CA_A1);
    }

    GXSetNumTevStages(numTevStages);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    if (numTevStages > 1) {
        /* a second stage modulates the texture */
        GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_CPREV, GX_CC_TEXC, GX_CC_ZERO);
        GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_APREV, GX_CA_TEXA, GX_CA_ZERO);
        GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
        GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
        GXSetNumTexGens(1);
        GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    } else if (flags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) {
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetNumTexGens(1);
        GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    } else {
        GXSetNumTexGens(0);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    }
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0, chanLightingColEnable, chanAmbColSrc, chanMatColSrc, lightMask,
                  GX_DF_CLAMP, GX_AF_SPOT);
    GXSetChanCtrl(GX_ALPHA0, chanLightingAlpEnable, chanAmbAlpSrc, chanMatAlpSrc, 0, GX_DF_NONE,
                  GX_AF_NONE);
    GXSetChanCtrl(GX_COLOR1, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_NONE, GX_AF_NONE);
    GXSetChanCtrl(GX_ALPHA1, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_NONE, GX_AF_NONE);
    return matFunc;
}
