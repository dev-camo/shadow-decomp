/* RenderWare GameCube driver: the texture plugin, which keeps a GX texture object for every texture,
 * setting textures on GX texture maps, and a texture's GX LOD parameters. */
#include "rw/rpworld.h"
#include <dolphin/gx.h>

/* The number of GX texture maps */
#define NUMTEXTUREMAPS 8

/* The GX minification and magnification filters of each RenderWare filter mode */
static GXTexFilter _RwDlFilterModeConvTable[7][2] = {
    {GX_NEAR, GX_NEAR},           /* none */
    {GX_NEAR, GX_NEAR},           /* rwFILTERNEAREST */
    {GX_LINEAR, GX_LINEAR},       /* rwFILTERLINEAR */
    {GX_NEAR_MIP_NEAR, GX_NEAR},  /* rwFILTERMIPNEAREST */
    {GX_LIN_MIP_NEAR, GX_LINEAR}, /* rwFILTERMIPLINEAR */
    {GX_NEAR_MIP_LIN, GX_NEAR},   /* rwFILTERLINEARMIPNEAREST */
    {GX_LIN_MIP_LIN, GX_LINEAR},  /* rwFILTERLINEARMIPLINEAR */
};

/* The GX wrap mode of each RenderWare texture addressing mode */
static GXTexWrapMode _RwDlAddressConvTable[5] = {
    GX_CLAMP,  /* none */
    GX_REPEAT, /* rwTEXTUREADDRESSWRAP */
    GX_MIRROR, /* rwTEXTUREADDRESSMIRROR */
    GX_CLAMP,  /* rwTEXTUREADDRESSCLAMP */
    GX_CLAMP,  /* rwTEXTUREADDRESSBORDER */
};

/* The texture last set on each GX texture map */
static RwTexture *_RwDlTextureCache[NUMTEXTUREMAPS] = {NULL};

/* The texture plugin's offset */
RwInt32 _RwGameCubeTextureExtOffset;

/* The texture plugin data of a texture */
#define TEXTUREEXT(texture) RWPLUGINOFFSET(_rwDlTextureExt, (texture), _RwGameCubeTextureExtOffset)

/* The texture plugin constructor: the texture object is built when the texture is first set */
static void *_rwDlTextureConst(void *object, RwInt32 offset, RwInt32 size) {
    TEXTUREEXT((RwTexture *)object)->flags = rwGAMECUBETEXTURENOTBUILT;
    return object;
}

/* The texture plugin destructor: forgets the texture on the texture maps it was set on */
static void *_rwDlTextureDest(void *object, RwInt32 offset, RwInt32 size) {
    RwInt32 i;

    for (i = 0; i < NUMTEXTUREMAPS; i++) {
        if (object == _RwDlTextureCache[i]) {
            _RwDlTextureCache[i] = NULL;
        }
    }
    return object;
}

/* Forgets the textures set on all texture maps */
void _rwDlTextureCacheInit(void) {
    RwUInt32 i = NUMTEXTUREMAPS;

    while (i--) {
        _RwDlTextureCache[i] = NULL;
    }
}

/* Registers the texture plugin; returns its offset */
RwInt32 _rwDlTexturePluginAttach(void) {
    return _RwGameCubeTextureExtOffset =
               RwTextureRegisterPlugin(sizeof(_rwDlTextureExt), rwID_DEVICEMODULE,
                                       _rwDlTextureConst, _rwDlTextureDest, NULL);
}

/* Builds a texture's GX texture object from its raster with the given LOD parameters, recording
 * the filter mode and addressing it was built with. tlut is the TLUT name of a palettized texture
 * that does not keep its own. */
static inline void _rwGameCubeTextureSetLOD(RwTexture *texture, RwUInt32 tlut, RwReal lodBias,
                                            RwBool biasClamp, RwBool edgeLOD, RwInt32 maxAniso) {
    RwRaster *raster = texture->raster;
    _rwDlTextureExt *textureExt = TEXTUREEXT(texture);
    RwGameCubeRasterExtension *rasterExt =
        RWPLUGINOFFSET(RwGameCubeRasterExtension, raster->parent, _RwGameCubeRasterExtOffset);
    RwInt32 format = RwRasterGetFormat(raster);
    RwInt32 filter;
    GXTexFilter minFilter;
    GXTexFilter magFilter;

    if (format & rwRASTERFORMATPALMASK) {
        GXInitTexObjCI((GXTexObj *)textureExt->texObj, rasterExt->pixels, raster->width,
                       raster->height, rasterExt->format,
                       _RwDlAddressConvTable[RwTextureGetAddressingU(texture)],
                       _RwDlAddressConvTable[RwTextureGetAddressingV(texture)],
                       (format & rwRASTERFORMATMIPMAP) ? GX_TRUE : GX_FALSE,
                       (textureExt->flags & rwGAMECUBETEXTUREPRELOADED)
                           ? GXGetTexObjTlut((GXTexObj *)textureExt->texObj)
                           : tlut);

        /* palettized textures do not interpolate between mip levels: the filter modes that do use
         * the filters of rwFILTERMIPLINEAR */
        filter = RwTextureGetFilterMode(texture);
        if (filter == rwFILTERLINEARMIPLINEAR || filter == rwFILTERLINEARMIPNEAREST) {
            minFilter = _RwDlFilterModeConvTable[rwFILTERMIPLINEAR][0];
            magFilter = _RwDlFilterModeConvTable[rwFILTERMIPLINEAR][1];
        } else {
            minFilter = _RwDlFilterModeConvTable[filter][0];
            magFilter = _RwDlFilterModeConvTable[filter][1];
        }
    } else {
        GXInitTexObj((GXTexObj *)textureExt->texObj, rasterExt->pixels, raster->width,
                     raster->height, rasterExt->format,
                     _RwDlAddressConvTable[RwTextureGetAddressingU(texture)],
                     _RwDlAddressConvTable[RwTextureGetAddressingV(texture)],
                     (format & rwRASTERFORMATMIPMAP) ? GX_TRUE : GX_FALSE);
        minFilter = _RwDlFilterModeConvTable[RwTextureGetFilterMode(texture)][0];
        magFilter = _RwDlFilterModeConvTable[RwTextureGetFilterMode(texture)][1];
    }

    GXInitTexObjLOD((GXTexObj *)textureExt->texObj, minFilter, magFilter, 0.0f, rasterExt->maxLOD,
                    lodBias, biasClamp, edgeLOD, maxAniso);
    textureExt->flags = ((textureExt->flags & ~rwGAMECUBETEXTUREFILTERADDRESSINGMASK) |
                         (texture->filterAddressing & rwGAMECUBETEXTUREFILTERADDRESSINGMASK)) &
                        ~rwGAMECUBETEXTURENOTBUILT;
}

/* Sets a texture on a GX texture map (stage); a NULL texture sets _RwDlTexture with the white
 * raster. The texture object is built the first time and rebuilt when the texture's filter mode or
 * addressing changed, or when a palettized texture is set on another texture map, whose TLUT it
 * then uses; a rebuild keeps the texture object's LOD parameters. */
void _rwDlTextureSet(RwTexture *texture, RwInt32 stage) {
    _rwDlTextureExt *textureExt;
    RwGameCubeRasterExtension *rasterExt;
    RwRaster *raster;

    if (texture == NULL) {
        texture = _RwDlTexture;
        _rwDlTextureSetRaster(_RwDlTexture, _RwDlRasterWhite, 0);
    }
    raster = texture->raster;
    textureExt = TEXTUREEXT(texture);
    rasterExt =
        RWPLUGINOFFSET(RwGameCubeRasterExtension, raster->parent, _RwGameCubeRasterExtOffset);
    rasterExt->token = _RwDlTokenCurrent;

    if (RwRasterGetFormat(raster) & rwRASTERFORMATPALMASK) {
        if (textureExt->flags & rwGAMECUBETEXTURENOTBUILT) {
            _rwGameCubeTextureSetLOD(texture, stage, 0.0f, TRUE, TRUE, GX_ANISO_1);
        } else if ((texture->filterAddressing & rwGAMECUBETEXTUREFILTERADDRESSINGMASK) !=
                   (textureExt->flags & rwGAMECUBETEXTUREFILTERADDRESSINGMASK)) {
            _rwGameCubeTextureSetLOD(texture, stage,
                                     GXGetTexObjLODBias((GXTexObj *)textureExt->texObj),
                                     GXGetTexObjBiasClamp((GXTexObj *)textureExt->texObj),
                                     GXGetTexObjEdgeLOD((GXTexObj *)textureExt->texObj),
                                     GXGetTexObjMaxAniso((GXTexObj *)textureExt->texObj));
        } else if (!(textureExt->flags & rwGAMECUBETEXTUREPRELOADED) &&
                   GXGetTexObjTlut((GXTexObj *)textureExt->texObj) != stage) {
            _rwGameCubeTextureSetLOD(texture, stage,
                                     GXGetTexObjLODBias((GXTexObj *)textureExt->texObj),
                                     GXGetTexObjBiasClamp((GXTexObj *)textureExt->texObj),
                                     GXGetTexObjEdgeLOD((GXTexObj *)textureExt->texObj),
                                     GXGetTexObjMaxAniso((GXTexObj *)textureExt->texObj));
        }
        if (!(textureExt->flags & rwGAMECUBETEXTUREPRELOADED)) {
            GXLoadTlut((GXTlutObj *)rasterExt->tlutObj, stage);
        }
    } else if (textureExt->flags & rwGAMECUBETEXTURENOTBUILT) {
        _rwGameCubeTextureSetLOD(texture, 0, 0.0f, TRUE, TRUE, GX_ANISO_1);
    } else if ((texture->filterAddressing & rwGAMECUBETEXTUREFILTERADDRESSINGMASK) !=
               (textureExt->flags & rwGAMECUBETEXTUREFILTERADDRESSINGMASK)) {
        _rwGameCubeTextureSetLOD(texture, 0, GXGetTexObjLODBias((GXTexObj *)textureExt->texObj),
                                 GXGetTexObjBiasClamp((GXTexObj *)textureExt->texObj),
                                 GXGetTexObjEdgeLOD((GXTexObj *)textureExt->texObj),
                                 GXGetTexObjMaxAniso((GXTexObj *)textureExt->texObj));
    }

    if (!(textureExt->flags & rwGAMECUBETEXTUREPRELOADED)) {
        GXLoadTexObj((GXTexObj *)textureExt->texObj, stage);
    } else {
        GXLoadTexObjPreLoaded((GXTexObj *)textureExt->texObj, rasterExt->region, stage);
    }
    _RwDlTextureCache[stage] = texture;
}

/* Sets a texture's GX LOD parameters, building its texture object */
void RwGameCubeTextureSetLOD(RwTexture *texture, RwReal lodBias, RwBool biasClamp, RwBool edgeLOD,
                             RwInt32 maxAniso) {
    _rwGameCubeTextureSetLOD(texture, 0, lodBias, biasClamp, edgeLOD, maxAniso);
}

/* Gets a texture's GX LOD parameters; a texture whose object is not built yet reports the ones it
 * will be built with */
void fn_8049A6E4(RwTexture *texture, RwReal *lodBias, RwBool *biasClamp, RwBool *edgeLOD,
                 RwInt32 *maxAniso) {
    _rwDlTextureExt *textureExt = TEXTUREEXT(texture);

    if (textureExt->flags & rwGAMECUBETEXTURENOTBUILT) {
        *lodBias = 0.0f;
        *biasClamp = TRUE;
        *edgeLOD = TRUE;
        *maxAniso = GX_ANISO_1;
    } else {
        *lodBias = GXGetTexObjLODBias((GXTexObj *)textureExt->texObj);
        *biasClamp = GXGetTexObjBiasClamp((GXTexObj *)textureExt->texObj);
        *edgeLOD = GXGetTexObjEdgeLOD((GXTexObj *)textureExt->texObj);
        *maxAniso = GXGetTexObjMaxAniso((GXTexObj *)textureExt->texObj);
    }
}
