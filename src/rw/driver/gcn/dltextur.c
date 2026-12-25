/* RenderWare GameCube driver: the texture plugin, which keeps a GX texture object for every
 * texture, setting textures on GX texture maps, and a texture's GX LOD parameters. */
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
    _rwDlTextureExt *texExt = TEXTUREEXT((RwTexture *)object);

    texExt->flags = rwGAMECUBETEXTURENOTBUILT;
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
    RwUInt32 numTextures = NUMTEXTUREMAPS;

    while (numTextures--) {
        _RwDlTextureCache[numTextures] = NULL;
    }
}

/* Registers the texture plugin; returns its offset */
void _rwDlTexturePluginAttach(void) {
    _RwGameCubeTextureExtOffset = RwTextureRegisterPlugin(
        sizeof(_rwDlTextureExt), rwID_DEVICEMODULE, _rwDlTextureConst, _rwDlTextureDest, NULL);
}

/* Builds a texture's GX texture object from its raster with the given LOD parameters, recording
 * the filter mode and addressing it was built with. name is the TLUT name of a palettized texture
 * that does not keep its own. */
static void _rwGameCubeTextureSetLOD(RwTexture *texture, RwReal lodBias, RwBool biasClamp,
                                     RwBool edgeLod, RwUInt32 maxAniso, RwInt32 name) {
    RwRaster *raster = texture->raster;
    _rwDlTextureExt *texExt = TEXTUREEXT(texture);
    RwGameCubeRasterExtension *rasExt =
        RWPLUGINOFFSET(RwGameCubeRasterExtension, raster->parent, _RwGameCubeRasterExtOffset);
    RwInt32 format = RwRasterGetFormat(raster);
    GXTexFilter minTexFilter;
    GXTexFilter magTexFilter;

    if (format & rwRASTERFORMATPALMASK) {
        RwUInt32 tlutName;

        if (texExt->flags & rwGAMECUBETEXTUREPRELOADED) {
            tlutName = GXGetTexObjTlut((GXTexObj *)texExt->texObj);
        } else {
            tlutName = name;
        }
        GXInitTexObjCI((GXTexObj *)texExt->texObj, rasExt->pixels, raster->width, raster->height,
                       rasExt->format, _RwDlAddressConvTable[RwTextureGetAddressingU(texture)],
                       _RwDlAddressConvTable[RwTextureGetAddressingV(texture)],
                       (format & rwRASTERFORMATMIPMAP) ? GX_TRUE : GX_FALSE, tlutName);

        /* palettized textures do not interpolate between mip levels: the filter modes that do use
         * the filters of rwFILTERMIPLINEAR */
        if (RwTextureGetFilterMode(texture) == rwFILTERLINEARMIPLINEAR ||
            RwTextureGetFilterMode(texture) == rwFILTERLINEARMIPNEAREST) {
            minTexFilter = _RwDlFilterModeConvTable[rwFILTERMIPLINEAR][0];
            magTexFilter = _RwDlFilterModeConvTable[rwFILTERMIPLINEAR][1];
        } else {
            minTexFilter = _RwDlFilterModeConvTable[RwTextureGetFilterMode(texture)][0];
            magTexFilter = _RwDlFilterModeConvTable[RwTextureGetFilterMode(texture)][1];
        }
    } else {
        GXInitTexObj((GXTexObj *)texExt->texObj, rasExt->pixels, raster->width, raster->height,
                     rasExt->format, _RwDlAddressConvTable[RwTextureGetAddressingU(texture)],
                     _RwDlAddressConvTable[RwTextureGetAddressingV(texture)],
                     (format & rwRASTERFORMATMIPMAP) ? GX_TRUE : GX_FALSE);
        minTexFilter = _RwDlFilterModeConvTable[RwTextureGetFilterMode(texture)][0];
        magTexFilter = _RwDlFilterModeConvTable[RwTextureGetFilterMode(texture)][1];
    }

    GXInitTexObjLOD((GXTexObj *)texExt->texObj, minTexFilter, magTexFilter, 0.0f, rasExt->maxLOD,
                    lodBias, biasClamp, edgeLod, maxAniso);
    texExt->flags = ((texExt->flags & ~rwGAMECUBETEXTUREFILTERADDRESSINGMASK) |
                     (texture->filterAddressing & rwGAMECUBETEXTUREFILTERADDRESSINGMASK)) &
                    ~rwGAMECUBETEXTURENOTBUILT;
}

/* Sets a texture on a GX texture map (index); a NULL texture sets _RwDlTexture with the white
 * raster. The texture object is built the first time and rebuilt when the texture's filter mode or
 * addressing changed, or when a palettized texture is set on another texture map, whose TLUT it
 * then uses; a rebuild keeps the texture object's LOD parameters. */
void _rwDlTextureSet(RwTexture *texture, RwInt32 index) {
    RwRaster *raster;
    RwGameCubeRasterExtension *rasExt;
    _rwDlTextureExt *texExt;

    if (texture == NULL) {
        texture = _RwDlTexture;
        _rwDlTextureSetRaster(_RwDlTexture, _RwDlRasterWhite, 0);
    }
    raster = texture->raster;
    texExt = TEXTUREEXT(texture);
    rasExt = RWPLUGINOFFSET(RwGameCubeRasterExtension, raster->parent, _RwGameCubeRasterExtOffset);
    rasExt->token = _rwDlTokenGetCurrent();

    if (RwRasterGetFormat(raster) & rwRASTERFORMATPALMASK) {
        if (texExt->flags & rwGAMECUBETEXTURENOTBUILT) {
            _rwGameCubeTextureSetLOD(texture, 0.0f, TRUE, TRUE, GX_ANISO_1, index);
        } else if ((texture->filterAddressing & rwGAMECUBETEXTUREFILTERADDRESSINGMASK) !=
                   (texExt->flags & rwGAMECUBETEXTUREFILTERADDRESSINGMASK)) {
            _rwGameCubeTextureSetLOD(texture, GXGetTexObjLODBias((GXTexObj *)texExt->texObj),
                                     GXGetTexObjBiasClamp((GXTexObj *)texExt->texObj),
                                     GXGetTexObjEdgeLOD((GXTexObj *)texExt->texObj),
                                     GXGetTexObjMaxAniso((GXTexObj *)texExt->texObj), index);
        } else if (!(texExt->flags & rwGAMECUBETEXTUREPRELOADED) &&
                   GXGetTexObjTlut((GXTexObj *)texExt->texObj) != index) {
            _rwGameCubeTextureSetLOD(texture, GXGetTexObjLODBias((GXTexObj *)texExt->texObj),
                                     GXGetTexObjBiasClamp((GXTexObj *)texExt->texObj),
                                     GXGetTexObjEdgeLOD((GXTexObj *)texExt->texObj),
                                     GXGetTexObjMaxAniso((GXTexObj *)texExt->texObj), index);
        }
        if (!(texExt->flags & rwGAMECUBETEXTUREPRELOADED)) {
            GXLoadTlut((GXTlutObj *)rasExt->tlutObj, index);
        }
    } else if (texExt->flags & rwGAMECUBETEXTURENOTBUILT) {
        _rwGameCubeTextureSetLOD(texture, 0.0f, TRUE, TRUE, GX_ANISO_1, 0);
    } else if ((texture->filterAddressing & rwGAMECUBETEXTUREFILTERADDRESSINGMASK) !=
               (texExt->flags & rwGAMECUBETEXTUREFILTERADDRESSINGMASK)) {
        _rwGameCubeTextureSetLOD(texture, GXGetTexObjLODBias((GXTexObj *)texExt->texObj),
                                 GXGetTexObjBiasClamp((GXTexObj *)texExt->texObj),
                                 GXGetTexObjEdgeLOD((GXTexObj *)texExt->texObj),
                                 GXGetTexObjMaxAniso((GXTexObj *)texExt->texObj), 0);
    }

    if (!(texExt->flags & rwGAMECUBETEXTUREPRELOADED)) {
        GXLoadTexObj((GXTexObj *)texExt->texObj, index);
    } else {
        GXLoadTexObjPreLoaded((GXTexObj *)texExt->texObj, rasExt->region, index);
    }
    _RwDlTextureCache[index] = texture;
}

/* Sets a texture's GX LOD parameters, building its texture object */
void RwGameCubeTextureSetLOD(RwTexture *texture, RwReal lodBias, RwBool biasClamp, RwBool edgeLod,
                             RwUInt32 maxAniso) {
    _rwGameCubeTextureSetLOD(texture, lodBias, biasClamp, edgeLod, maxAniso, 0);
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
