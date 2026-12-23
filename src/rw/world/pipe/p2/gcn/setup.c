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
static void MatFunc1(RwRGBAReal *ambient, RwRGBA *color, RwReal ambientCoef) {
    GXColor ambientColor;

    ambientColor.r = color->red * (ambient->red * ambientCoef);
    ambientColor.g = color->green * (ambient->green * ambientCoef);
    ambientColor.b = color->blue * (ambient->blue * ambientCoef);
    ambientColor.a = 0;
    GXSetTevColor(GX_TEVREG0, *(GXColor *)color);
    GXSetTevColor(GX_TEVREG1, ambientColor);
}

/* the ambient light in TEV register 1 */
static void MatFunc2(RwRGBAReal *ambient, RwRGBA *color, RwReal ambientCoef) {
    GXColor ambientColor;
    RwReal scale = 255.0f * ambientCoef;

    ambientColor.r = ambient->red * scale;
    ambientColor.g = ambient->green * scale;
    ambientColor.b = ambient->blue * scale;
    ambientColor.a = 0;
    GXSetTevColor(GX_TEVREG1, ambientColor);
}

/* the ambient light as the channel ambient colour */
static void MatFunc3(RwRGBAReal *ambient, RwRGBA *color, RwReal ambientCoef) {
    GXColor ambientColor;
    RwReal scale = 255.0f * ambientCoef;

    ambientColor.r = ambient->red * scale;
    ambientColor.g = ambient->green * scale;
    ambientColor.b = ambient->blue * scale;
    ambientColor.a = 0;
    GXSetChanAmbColor(GX_COLOR0, ambientColor);
}

/* the material colour as the channel material colour, and the ambient light as the channel
 * ambient colour */
static void MatFunc4(RwRGBAReal *ambient, RwRGBA *color, RwReal ambientCoef) {
    GXColor ambientColor;
    RwReal scale = 255.0f * ambientCoef;

    ambientColor.r = ambient->red * scale;
    ambientColor.g = ambient->green * scale;
    ambientColor.b = ambient->blue * scale;
    ambientColor.a = 0;
    GXSetChanMatColor(GX_COLOR0A0, *(GXColor *)color);
    GXSetChanAmbColor(GX_COLOR0, ambientColor);
}

/* the material colour as the channel material colour */
static void MatFunc5(RwRGBAReal *ambient, RwRGBA *color, RwReal ambientCoef) {
    GXSetChanMatColor(GX_COLOR0A0, *(GXColor *)color);
}

/* the ambient light as the channel material colour */
static void MatFunc6(RwRGBAReal *ambient, RwRGBA *color, RwReal ambientCoef) {
    GXColor ambientColor;
    RwReal scale = 255.0f * ambientCoef;

    ambientColor.r = ambient->red * scale;
    ambientColor.g = ambient->green * scale;
    ambientColor.b = ambient->blue * scale;
    ambientColor.a = 0;
    GXSetChanMatColor(GX_COLOR0, ambientColor);
}

/* Sets up the GX colour channels and TEV stages for a mesh with the geometry flags, the hardware
 * lights in lightMask, whether it has ambient light and whether its prelit colours have alpha.
 * Returns the callback that sets each material's colour, or NULL. */
RpGameCubeMaterialColorCallBack _rwDlObjectRenderSetup(RwInt32 geometryFlags, RwUInt32 lightMask,
                                                       RwBool hasAmbient, RwBool prelitAlpha) {
    RwUInt32 textured = geometryFlags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2);
    RpGameCubeMaterialColorCallBack setMaterialColor = NULL;
    GXBool colorLighting;
    GXBool alphaLighting;
    GXColorSrc colorMaterialSource;
    GXColorSrc alphaMaterialSource;
    GXColorSrc colorAmbientSource;
    GXColorSrc alphaAmbientSource;
    RwUInt8 numStages;

    if (textured) {
        RwUInt32 prelit = geometryFlags & rpGEOMETRYPRELIT;

        if (prelit && hasAmbient == TRUE) {
            if (lightMask != 0) {
                if (geometryFlags & rpGEOMETRYMODULATEMATERIALCOLOR) {
                    setMaterialColor = MatFunc1;
                } else {
                    GXSetTevColor(GX_TEVREG0, OpaqueWhite);
                    setMaterialColor = MatFunc2;
                }
                colorMaterialSource = GX_SRC_REG;
                alphaMaterialSource = GX_SRC_REG;
                GXSetChanMatColor(GX_COLOR0A0, OpaqueWhite);
                colorLighting = GX_TRUE;
                colorAmbientSource = GX_SRC_VTX;
                if (prelitAlpha == TRUE) {
                    alphaAmbientSource = GX_SRC_VTX;
                    alphaLighting = GX_TRUE;
                } else {
                    alphaAmbientSource = GX_SRC_REG;
                    GXSetChanAmbColor(GX_ALPHA0, OpaqueBlack);
                    alphaLighting = GX_FALSE;
                }
            } else {
                if (geometryFlags & rpGEOMETRYMODULATEMATERIALCOLOR) {
                    setMaterialColor = MatFunc1;
                } else {
                    GXSetTevColor(GX_TEVREG0, OpaqueWhite);
                    setMaterialColor = MatFunc2;
                }
                colorAmbientSource = GX_SRC_REG;
                alphaAmbientSource = GX_SRC_REG;
                colorMaterialSource = GX_SRC_VTX;
                if (prelitAlpha == TRUE) {
                    alphaMaterialSource = GX_SRC_VTX;
                } else {
                    alphaMaterialSource = GX_SRC_REG;
                    GXSetChanMatColor(GX_ALPHA0, OpaqueBlack);
                }
                colorLighting = GX_FALSE;
                alphaLighting = GX_FALSE;
            }
            /* the vertex colour lit by the light colour, plus the ambient light */
            numStages = 2;
            GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_RASC, GX_CC_C0, GX_CC_C1);
            GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_RASA, GX_CA_A0, GX_CA_A1);
        } else {
            if (lightMask != 0) {
                if (geometryFlags & rpGEOMETRYMODULATEMATERIALCOLOR) {
                    colorMaterialSource = GX_SRC_REG;
                    alphaMaterialSource = GX_SRC_REG;
                    colorLighting = GX_TRUE;
                    if (prelit) {
                        colorAmbientSource = GX_SRC_VTX;
                        if (prelitAlpha == TRUE) {
                            alphaAmbientSource = GX_SRC_VTX;
                            alphaLighting = GX_TRUE;
                        } else {
                            alphaAmbientSource = GX_SRC_REG;
                            GXSetChanAmbColor(GX_ALPHA0, OpaqueBlack);
                            alphaLighting = GX_FALSE;
                        }
                        setMaterialColor = MatFunc5;
                    } else {
                        colorAmbientSource = GX_SRC_REG;
                        alphaAmbientSource = GX_SRC_REG;
                        alphaLighting = GX_FALSE;
                        GXSetChanAmbColor(GX_ALPHA0, OpaqueBlack);
                        setMaterialColor = MatFunc4;
                    }
                } else {
                    colorMaterialSource = GX_SRC_REG;
                    alphaMaterialSource = GX_SRC_REG;
                    GXSetChanMatColor(GX_COLOR0A0, OpaqueWhite);
                    colorLighting = GX_TRUE;
                    if (prelit) {
                        colorAmbientSource = GX_SRC_VTX;
                        if (prelitAlpha == TRUE) {
                            alphaAmbientSource = GX_SRC_VTX;
                            alphaLighting = GX_TRUE;
                        } else {
                            alphaAmbientSource = GX_SRC_REG;
                            alphaLighting = GX_FALSE;
                        }
                    } else {
                        colorAmbientSource = GX_SRC_REG;
                        alphaAmbientSource = GX_SRC_REG;
                        setMaterialColor = MatFunc3;
                        alphaLighting = GX_FALSE;
                    }
                }
            } else if (geometryFlags & rpGEOMETRYMODULATEMATERIALCOLOR) {
                colorMaterialSource = GX_SRC_REG;
                alphaMaterialSource = GX_SRC_REG;
                colorLighting = GX_TRUE;
                if (prelit) {
                    colorAmbientSource = GX_SRC_VTX;
                    if (prelitAlpha == TRUE) {
                        alphaAmbientSource = GX_SRC_VTX;
                        alphaLighting = GX_TRUE;
                    } else {
                        alphaAmbientSource = GX_SRC_REG;
                        GXSetChanAmbColor(GX_ALPHA0, OpaqueBlack);
                        alphaLighting = GX_FALSE;
                    }
                    setMaterialColor = MatFunc5;
                } else {
                    colorAmbientSource = GX_SRC_REG;
                    alphaAmbientSource = GX_SRC_REG;
                    alphaLighting = GX_FALSE;
                    GXSetChanAmbColor(GX_ALPHA0, OpaqueBlack);
                    setMaterialColor = MatFunc4;
                }
            } else {
                if (prelit) {
                    colorMaterialSource = GX_SRC_VTX;
                    if (prelitAlpha == TRUE) {
                        alphaMaterialSource = GX_SRC_VTX;
                    } else {
                        alphaMaterialSource = GX_SRC_REG;
                        GXSetChanMatColor(GX_ALPHA0, OpaqueBlack);
                    }
                } else {
                    colorMaterialSource = GX_SRC_REG;
                    alphaMaterialSource = GX_SRC_REG;
                    GXSetChanMatColor(GX_ALPHA0, OpaqueBlack);
                    setMaterialColor = MatFunc6;
                }
                colorLighting = GX_FALSE;
                alphaLighting = GX_FALSE;
                colorAmbientSource = GX_SRC_REG;
                alphaAmbientSource = GX_SRC_REG;
            }
            /* the lit colour modulates the texture */
            numStages = 1;
            GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_RASC, GX_CC_TEXC, GX_CC_ZERO);
            GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_RASA, GX_CA_TEXA, GX_CA_ZERO);
        }
    } else {
        if (lightMask != 0) {
            colorMaterialSource = GX_SRC_REG;
            alphaMaterialSource = GX_SRC_REG;
            GXSetChanMatColor(GX_COLOR0A0, OpaqueWhite);
            colorLighting = GX_TRUE;
            if (geometryFlags & rpGEOMETRYPRELIT) {
                colorAmbientSource = GX_SRC_VTX;
                if (prelitAlpha == TRUE) {
                    alphaAmbientSource = GX_SRC_VTX;
                    alphaLighting = GX_TRUE;
                } else {
                    alphaAmbientSource = GX_SRC_REG;
                    alphaLighting = GX_FALSE;
                }
            } else {
                colorAmbientSource = GX_SRC_REG;
                alphaAmbientSource = GX_SRC_REG;
                alphaLighting = GX_FALSE;
                GXSetChanAmbColor(GX_COLOR0A0, OpaqueBlack);
            }
        } else {
            if (geometryFlags & rpGEOMETRYPRELIT) {
                colorMaterialSource = GX_SRC_VTX;
                if (prelitAlpha == TRUE) {
                    alphaMaterialSource = GX_SRC_VTX;
                } else {
                    alphaMaterialSource = GX_SRC_REG;
                    GXSetChanMatColor(GX_ALPHA0, OpaqueBlack);
                }
            } else {
                colorMaterialSource = GX_SRC_REG;
                alphaMaterialSource = GX_SRC_REG;
                GXSetChanMatColor(GX_COLOR0A0, OpaqueBlack);
            }
            colorAmbientSource = GX_SRC_REG;
            alphaAmbientSource = GX_SRC_REG;
            colorLighting = GX_FALSE;
            alphaLighting = GX_FALSE;
        }
        numStages = 1;
        if (geometryFlags & rpGEOMETRYMODULATEMATERIALCOLOR) {
            setMaterialColor = MatFunc1;
        } else {
            GXSetTevColor(GX_TEVREG0, OpaqueWhite);
            setMaterialColor = MatFunc2;
        }
        /* the lit colour times the material colour, plus the ambient light */
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_RASC, GX_CC_C0, GX_CC_C1);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_RASA, GX_CA_A0, GX_CA_A1);
    }

    GXSetNumTevStages(numStages);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    if (numStages > 1) {
        /* a second stage modulates the texture */
        GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_CPREV, GX_CC_TEXC, GX_CC_ZERO);
        GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_APREV, GX_CA_TEXA, GX_CA_ZERO);
        GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
        GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
        GXSetNumTexGens(1);
        GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    } else if (textured) {
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetNumTexGens(1);
        GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    } else {
        GXSetNumTexGens(0);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    }
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0, colorLighting, colorAmbientSource, colorMaterialSource, lightMask,
                  GX_DF_CLAMP, GX_AF_SPOT);
    GXSetChanCtrl(GX_ALPHA0, alphaLighting, alphaAmbientSource, alphaMaterialSource, 0, GX_DF_NONE,
                  GX_AF_NONE);
    GXSetChanCtrl(GX_COLOR1, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_NONE, GX_AF_NONE);
    GXSetChanCtrl(GX_ALPHA1, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_NONE, GX_AF_NONE);
    return setMaterialColor;
}
