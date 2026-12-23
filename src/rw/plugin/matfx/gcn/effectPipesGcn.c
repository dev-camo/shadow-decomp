/* RenderWare material effects plugin (plugin ID 0x120), GameCube: rendering a mesh with its
 * material's effects (a second texture pass, texture coordinate transforms, environment and bump
 * mapping, or a GameCube multi-texture effect), the atomic and world sector instance and render
 * callbacks, and the material effects pipelines. */
#include "rw/rpmatfx.h"
#include <dolphin/gx.h>
#include <dolphin/mtx.h>
#include <math.h>
#include "layout_check.h"

/* the pipelines' plugin data (inferred) */
#define rpMATFXATOMICPIPELINE 1
#define rpMATFXWORLDSECTORPIPELINE 2

/* white and opaque black */
static const GXColor lbl_805FB450 = {255, 255, 255, 255};
static const GXColor lbl_805FB454 = {0, 0, 0, 255};

/* The GX state that the material effects renderers share between the meshes of an object */
static struct {
    /* 0x0 */ RwBool channelDefault;       /* the colour channel is set up */
    /* 0x4 */ RpMaterial *channelMaterial; /* whose colours are set */
    /* 0x8 */ RwBool tevDefault;           /* a single texture stage is set up */
} lbl_805E32C8;
CHECK_SIZEOF(lbl_805E32C8, 0xC);

/* declared in reverse address order (the compiler places them in .sbss last first) */
static RxPipeline *lbl_805F16C0; /* the world sector pipeline */
static RxPipeline *lbl_805F16BC; /* the atomic pipeline */
RpGameCubeVertexFormat *lbl_805F16B8;

/* The compiler expanded the static inline functions of this file. A debug build of another GameCube
 * game with this version of the library has them as functions of their own, with these names,
 * parameters and variables. */

/* Sets up the GX colour channel for a mesh's lighting */
static inline void _rxGCChannelLightingSetup(RpGameCubeRenderMesh *pipeData) {
    RwInt32 flags = pipeData->geometryFlags;

    if (pipeData->numLights > 0) {
        GXColorSrc ambColorSrc;

        if (flags & rpGEOMETRYPRELIT) {
            ambColorSrc = GX_SRC_VTX;
        } else {
            ambColorSrc = GX_SRC_REG;
            if (!pipeData->hasAmbient) {
                GXSetChanAmbColor(GX_COLOR0A0, lbl_805FB454);
            }
        }
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_TRUE, ambColorSrc, GX_SRC_REG, pipeData->lightMask,
                      GX_DF_CLAMP, GX_AF_SPOT);
        if (!(flags & rpGEOMETRYMODULATEMATERIALCOLOR)) {
            GXSetChanMatColor(GX_COLOR0A0, lbl_805FB450);
        }
    } else if (flags & rpGEOMETRYPRELIT) {
        if (flags & rpGEOMETRYMODULATEMATERIALCOLOR) {
            GXSetNumChans(1);
            GXSetChanCtrl(GX_COLOR0A0, GX_TRUE, GX_SRC_VTX, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE,
                          GX_AF_NONE);
        } else {
            GXSetNumChans(1);
            GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE,
                          GX_AF_NONE);
        }
    } else {
        if (!pipeData->hasAmbient && !(flags & rpGEOMETRYMODULATEMATERIALCOLOR)) {
            GXSetChanMatColor(GX_COLOR0A0, lbl_805FB454);
        }
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE,
                      GX_AF_NONE);
    }
}

/* Sets the GX channel colours of a mesh for a material: with lights, the ambient light scaled by
 * the material's ambient coefficient and the material colour; without, the material colour lit by
 * the ambient light */
static void fn_804A2C90(RpGameCubeRenderMesh *pipeData, RpMaterial *material) {
    GXColor color;
    RwReal ambCoeff;
    RwRGBAReal *ambColor = &pipeData->ambientColor;
    RwRGBA *matColor = &material->color;

    if (pipeData->numLights > 0) {
        if (pipeData->hasAmbient && !(pipeData->geometryFlags & rpGEOMETRYPRELIT)) {
            ambCoeff = 255.0f * material->surfaceProps.ambient;
            color.a = 255;
            color.r = ambCoeff * ambColor->red;
            color.g = ambCoeff * ambColor->green;
            color.b = ambCoeff * ambColor->blue;
            GXSetChanAmbColor(GX_COLOR0A0, color);
        }
        if (pipeData->geometryFlags & rpGEOMETRYMODULATEMATERIALCOLOR) {
            /* an RwRGBA and a GXColor are both four bytes: red, green, blue, alpha */
            GXSetChanMatColor(GX_COLOR0A0, *(GXColor *)matColor);
        }
    } else if (pipeData->geometryFlags & rpGEOMETRYPRELIT) {
        if (pipeData->geometryFlags & rpGEOMETRYMODULATEMATERIALCOLOR) {
            GXSetChanMatColor(GX_COLOR0A0, *(GXColor *)matColor);
        }
    } else if (pipeData->hasAmbient) {
        ambCoeff = material->surfaceProps.ambient;
        if (pipeData->geometryFlags & rpGEOMETRYMODULATEMATERIALCOLOR) {
            color.r = matColor->red * (ambCoeff * ambColor->red);
            color.g = matColor->green * (ambCoeff * ambColor->green);
            color.b = matColor->blue * (ambCoeff * ambColor->blue);
            color.a = matColor->alpha;
        } else {
            /* the ambient light as a byte colour */
            ambCoeff *= 255.0f;
            color.a = 255;
            color.r = ambCoeff * ambColor->red;
            color.g = ambCoeff * ambColor->green;
            color.b = ambCoeff * ambColor->blue;
        }
        GXSetChanMatColor(GX_COLOR0A0, color);
    } else if (pipeData->geometryFlags & rpGEOMETRYMODULATEMATERIALCOLOR) {
        color.b = 0;
        color.g = 0;
        color.r = 0;
        color.a = matColor->alpha;
        GXSetChanMatColor(GX_COLOR0A0, color);
    }
}

/* Sets up a single texture stage, modulating the texture or passing the colour through */
static inline void _rxGCTevDefaultSetup(RpGameCubeRenderMesh *pipeData) {
    GXSetNumTevStages(1);
    if (pipeData->geometryFlags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) {
        GXSetNumTexGens(1);
        GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
    } else {
        GXSetNumTexGens(0);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    }
}

void fn_804A2F08(void) {
    lbl_805E32C8.tevDefault = FALSE;
    lbl_805E32C8.channelDefault = FALSE;
    lbl_805E32C8.channelMaterial = NULL;
}

/* Makes a texture matrix that projects normals: into the space of a frame (or of the camera), then
 * scaled and offset */
static inline void ProjectionMatrixInit(Mtx texMtx, RwMatrix *objectLTM, RwFrame *frame,
                                        RwReal scale, RwReal offset) {
    RwMatrix tmpMatrix;
    RwMatrix invFrameLTM;
    RwMatrix *matrix;

    if (frame != NULL) {
        RwMatrixInvert(&invFrameLTM, RwFrameGetLTM(frame));
        RwMatrixOrthoNormalize(&invFrameLTM, &invFrameLTM);
        matrix = &invFrameLTM;
    } else {
        matrix = &_RwDlInvCamLTM;
    }
    if (objectLTM != NULL) {
        RwMatrixMultiply(&tmpMatrix, objectLTM, matrix);
        RwMatrixOrthoNormalize(&tmpMatrix, &tmpMatrix);
        matrix = &tmpMatrix;
    }

    texMtx[0][0] = scale * matrix->right.x;
    texMtx[0][1] = scale * matrix->up.x;
    texMtx[0][2] = scale * matrix->at.x;
    texMtx[0][3] = offset;
    texMtx[1][0] = scale * matrix->right.y;
    texMtx[1][1] = scale * matrix->up.y;
    texMtx[1][2] = scale * matrix->at.y;
    texMtx[1][3] = offset;
}

/* Loads the texture matrix of an environment map. The game does not contain this function: its one
 * call here is expanded, and the linker leaves out a function that nothing calls. The debug build
 * has it at this place, as a global function, and so the literals -0.5f and 0.5f stand before the
 * other renderers' literals in .sdata2 (USA (GUPE8P) 0x805FB468). */
void _rpGCMatFxEnvMatrixSetup(RwMatrix *objectLTM, RwFrame *frame) {
    Mtx texMtx;

    ProjectionMatrixInit(texMtx, objectLTM, frame, -0.5f, 0.5f);
    GXLoadTexMtxImm(texMtx, GX_TEXMTX0, GX_MTX2x4);
}

/* Sets texture map 0, with alpha testing unless its raster is opaque */
static inline void SetSingleTextureWithAlphaComp(RwTexture *texture) {
    _rwDlTextureSet(texture, 0);
    if (texture != NULL && texture->raster != NULL) {
        RwGameCubeRasterExt *rasExt = RWPLUGINOFFSET(RwGameCubeRasterExt, texture->raster->parent,
                                                     _RwGameCubeRasterExtOffset);

        _rwDlRenderStateSetZCompLoc((rasExt->flags & rwGAMECUBERASTERHASALPHA) ? FALSE : TRUE);
    } else {
        _rwDlRenderStateSetZCompLoc(TRUE);
    }
}

/* Loads a texture matrix from a texture coordinate transform (a macro with an inferred name: the
 * debug build has no function for it) */
#define MATFXLOADUVTRANSFORM(mtx, matrix)                                                          \
    do {                                                                                           \
        (mtx)[0][0] = (matrix)->right.x;                                                           \
        (mtx)[0][1] = (matrix)->up.x;                                                              \
        (mtx)[0][2] = 0.0f;                                                                        \
        (mtx)[0][3] = (matrix)->pos.x;                                                             \
        (mtx)[1][0] = (matrix)->right.y;                                                           \
        (mtx)[1][1] = (matrix)->up.y;                                                              \
        (mtx)[1][2] = 0.0f;                                                                        \
        (mtx)[1][3] = (matrix)->pos.y;                                                             \
        GXLoadTexMtxImm((mtx), GX_TEXMTX0, GX_MTX2x4);                                             \
    } while (0)

/* Renders a mesh without material effects */
static inline void MeshRenderStandard(RpMesh *mesh, RpGameCubeDisplayList *dList,
                                      RpGameCubeRenderMesh *pipeData) {
    if (!lbl_805E32C8.channelDefault) {
        _rxGCChannelLightingSetup(pipeData);
        lbl_805E32C8.channelDefault = TRUE;
    }
    if (lbl_805E32C8.channelMaterial != mesh->material) {
        fn_804A2C90(pipeData, mesh->material);
        lbl_805E32C8.channelMaterial = mesh->material;
    }
    if (!lbl_805E32C8.tevDefault) {
        _rxGCTevDefaultSetup(pipeData);
        lbl_805E32C8.tevDefault = TRUE;
    }
    SetSingleTextureWithAlphaComp(mesh->material->texture);
    GXCallDisplayList(dList->data, dList->size);
}

/* Renders a mesh with its texture coordinates transformed */
static inline void MeshRenderUVAnim(RpMesh *mesh, RpGameCubeDisplayList *dList,
                                    RpGameCubeRenderMesh *pipeData) {
    MatFXUVAnimData *uvAnimData = &(*MATFXMATERIALGETDATA(mesh->material))->data[0].data.uvAnim;
    RwMatrix *matrix;
    Mtx mtx;

    if (!lbl_805E32C8.channelDefault) {
        _rxGCChannelLightingSetup(pipeData);
        lbl_805E32C8.channelDefault = TRUE;
    }
    if (lbl_805E32C8.channelMaterial != mesh->material) {
        fn_804A2C90(pipeData, mesh->material);
        lbl_805E32C8.channelMaterial = mesh->material;
    }
    if (!lbl_805E32C8.tevDefault) {
        _rxGCTevDefaultSetup(pipeData);
        lbl_805E32C8.tevDefault = TRUE;
    }
    matrix = uvAnimData->baseTransform;
    if (matrix != NULL) {
        MATFXLOADUVTRANSFORM(mtx, matrix);
        GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0);
        lbl_805E32C8.tevDefault = FALSE;
    }
    SetSingleTextureWithAlphaComp(mesh->material->texture);
    GXCallDisplayList(dList->data, dList->size);
}

/* Renders a mesh with a second texture pass blended over it.
 * Matching workaround: nothing uses vbHeader. The debug build has this variable here and in
 * fn_804A3308, in a register, so it is set there (what to is inferred from fn_804A5280). The
 * compiler counts it: with it the function has 519 statements and expressions, without it 509, and
 * up to 512 the compiler would expand the function in fn_804A457C, which calls it (0x804A47C4).
 * Revisit if the function turns out to be longer for another reason. */
static void fn_804A2F24(RpMesh *mesh, RpGameCubeDisplayList *dList,
                        RpGameCubeRenderMesh *pipeData) {
    RwInt32 srcBlend;
    RwInt32 dstBlend;
    RpGameCubeInstanceData *vbHeader = (RpGameCubeInstanceData *)(pipeData->repEntry + 1);
    MatFXDualData *dualData = &(*MATFXMATERIALGETDATA(mesh->material))->data[0].data.dual;

    if (!lbl_805E32C8.channelDefault) {
        _rxGCChannelLightingSetup(pipeData);
        lbl_805E32C8.channelDefault = TRUE;
    }
    if (lbl_805E32C8.channelMaterial != mesh->material) {
        fn_804A2C90(pipeData, mesh->material);
        lbl_805E32C8.channelMaterial = mesh->material;
    }
    if (!lbl_805E32C8.tevDefault) {
        _rxGCTevDefaultSetup(pipeData);
        lbl_805E32C8.tevDefault = TRUE;
    }
    SetSingleTextureWithAlphaComp(mesh->material->texture);
    GXCallDisplayList(dList->data, dList->size);

    RwRenderStateGet(rwRENDERSTATESRCBLEND, &srcBlend);
    RwRenderStateGet(rwRENDERSTATEDESTBLEND, &dstBlend);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)dualData->srcBlendMode);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)dualData->dstBlendMode);
    if (pipeData->geometryFlags & rpGEOMETRYTEXTURED2) {
        GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX1, GX_IDENTITY);
        lbl_805E32C8.tevDefault = FALSE;
    }
    SetSingleTextureWithAlphaComp(dualData->texture);
    GXCallDisplayList(dList->data, dList->size);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)srcBlend);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)dstBlend);
}

/* Renders a mesh with its base texture coordinates transformed, then a second texture pass with
 * its own transform */
static void fn_804A3308(RpMesh *mesh, RpGameCubeDisplayList *dList,
                        RpGameCubeRenderMesh *pipeData) {
    RwInt32 srcBlend;
    RwInt32 dstBlend;
    /* not used, as in fn_804A2F24 */
    RpGameCubeInstanceData *vbHeader = (RpGameCubeInstanceData *)(pipeData->repEntry + 1);
    MatFXDualData *dualData = &(*MATFXMATERIALGETDATA(mesh->material))->data[1].data.dual;
    MatFXUVAnimData *uvAnimData = &(*MATFXMATERIALGETDATA(mesh->material))->data[0].data.uvAnim;
    Mtx mtx;

    if (!lbl_805E32C8.channelDefault) {
        _rxGCChannelLightingSetup(pipeData);
        lbl_805E32C8.channelDefault = TRUE;
    }
    if (lbl_805E32C8.channelMaterial != mesh->material) {
        fn_804A2C90(pipeData, mesh->material);
        lbl_805E32C8.channelMaterial = mesh->material;
    }
    if (!lbl_805E32C8.tevDefault) {
        _rxGCTevDefaultSetup(pipeData);
        lbl_805E32C8.tevDefault = TRUE;
    }
    if (uvAnimData->baseTransform != NULL) {
        MATFXLOADUVTRANSFORM(mtx, uvAnimData->baseTransform);
        GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0);
    }
    SetSingleTextureWithAlphaComp(mesh->material->texture);
    GXCallDisplayList(dList->data, dList->size);

    /* the second pass uses the second texture coordinates when the geometry has them */
    if (pipeData->geometryFlags & rpGEOMETRYTEXTURED2) {
        if (uvAnimData->dualTransform != NULL) {
            MATFXLOADUVTRANSFORM(mtx, uvAnimData->dualTransform);
            GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX1, GX_TEXMTX0);
            lbl_805E32C8.tevDefault = FALSE;
        } else {
            GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX1, GX_IDENTITY);
            lbl_805E32C8.tevDefault = FALSE;
        }
    } else if (uvAnimData->dualTransform != NULL) {
        MATFXLOADUVTRANSFORM(mtx, uvAnimData->dualTransform);
        GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0);
        lbl_805E32C8.tevDefault = FALSE;
    } else if (uvAnimData->baseTransform != NULL) {
        GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    }

    RwRenderStateGet(rwRENDERSTATESRCBLEND, &srcBlend);
    RwRenderStateGet(rwRENDERSTATEDESTBLEND, &dstBlend);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)dualData->srcBlendMode);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)dualData->dstBlendMode);
    SetSingleTextureWithAlphaComp(dualData->texture);
    GXCallDisplayList(dList->data, dList->size);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)srcBlend);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)dstBlend);
}

/* Renders a mesh, then its environment map added over it: the map is looked up by the vertex
 * normals in the space of the map's frame, scaled by its coefficient, and weighted by the frame
 * buffer alpha if the material asks for it */
static void fn_804A388C(RpMesh *mesh, RpGameCubeDisplayList *dList, RwMatrix *objectLTM,
                        RpGameCubeRenderMesh *pipeData) {
    MatFXEnvMapData *envMapData = &(*MATFXMATERIALGETDATA(mesh->material))->data[0].data.envMap;
    RwInt32 srcBlend;
    RwInt32 dstBlend;
    GXColor shiney = {255, 255, 255, 255};

    if (!lbl_805E32C8.channelDefault) {
        _rxGCChannelLightingSetup(pipeData);
        lbl_805E32C8.channelDefault = TRUE;
    }
    if (lbl_805E32C8.channelMaterial != mesh->material) {
        fn_804A2C90(pipeData, mesh->material);
        lbl_805E32C8.channelMaterial = mesh->material;
    }
    if (!lbl_805E32C8.tevDefault) {
        _rxGCTevDefaultSetup(pipeData);
        lbl_805E32C8.tevDefault = TRUE;
    }
    _rwDlTextureSet(mesh->material->texture, 0);
    _rwDlRenderStateSetZCompLoc(TRUE);
    GXCallDisplayList(dList->data, dList->size);

    RwRenderStateGet(rwRENDERSTATESRCBLEND, &srcBlend);
    RwRenderStateGet(rwRENDERSTATEDESTBLEND, &dstBlend);
    RwRenderStateSet(rwRENDERSTATESRCBLEND,
                     (void *)(envMapData->useFrameBufferAlpha ? rwBLENDDESTALPHA : rwBLENDONE));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDONE);

    /* unlit, in the material colour's place the coefficient as a grey */
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_CLAMP,
                  GX_AF_NONE);
    GXSetChanCtrl(GX_COLOR1A1, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_CLAMP,
                  GX_AF_NONE);
    if (envMapData->coef < 1.0f) {
        RwUInt8 intensity = 255.9f * envMapData->coef;

        shiney.a = 255;
        shiney.b = intensity;
        shiney.g = intensity;
        shiney.r = intensity;
    } else {
        shiney.a = 255;
        shiney.b = 255;
        shiney.g = 255;
        shiney.r = 255;
    }
    GXSetChanMatColor(GX_COLOR0A0, shiney);
    GXSetNumTexGens(1);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_NRM, GX_TEXMTX0);
    GXSetNumTevStages(1);
    GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    lbl_805E32C8.channelMaterial = NULL;
    lbl_805E32C8.channelDefault = FALSE;
    lbl_805E32C8.tevDefault = FALSE;

    _rwDlTextureSet(envMapData->texture, 0);
    _rpGCMatFxEnvMatrixSetup(objectLTM, envMapData->frame);
    GXCallDisplayList(dList->data, dList->size);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)srcBlend);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)dstBlend);
}

/* Renders a mesh with its bump map, and its environment map when envMap is set, in one pass:
 * the bumped texture's alpha is looked up again with texture coordinates offset along the light
 * direction (an indirect stage) to shade the bumps, and the environment map is added weighted by
 * its coefficient or the frame buffer alpha */
static void fn_804A3DB0(RpMesh *mesh, RpGameCubeDisplayList *dList, RwMatrix *objectLTM,
                        RpGameCubeRenderMesh *pipeData, RwBool envMap) {
    MatFXBumpMapData *bumpData = &(*MATFXMATERIALGETDATA(mesh->material))->data[0].data.bumpMap;
    Mtx bumpMtx;
    GXTevStageID i;
    GXTevStageID indStage;

    if (!lbl_805E32C8.channelDefault) {
        _rxGCChannelLightingSetup(pipeData);
        lbl_805E32C8.channelDefault = TRUE;
    }
    if (lbl_805E32C8.channelMaterial != mesh->material) {
        fn_804A2C90(pipeData, mesh->material);
        lbl_805E32C8.channelMaterial = mesh->material;
    }
    lbl_805E32C8.tevDefault = FALSE;
    _rwDlTextureSet(bumpData->bumpedTexture, 0);
    _rwDlRenderStateSetZCompLoc(TRUE);

    /* offsets of the bump lookup: the light direction scaled to the bumpiness in texels */
    ProjectionMatrixInit(bumpMtx, objectLTM, bumpData->frame,
                         -bumpData->invBumpWidth * bumpData->coef, 0.0f);
    GXLoadTexMtxImm(bumpMtx, GX_TEXMTX0, GX_MTX2x4);

    if (envMap) {
        MatFXEnvMapData *envData = &(*MATFXMATERIALGETDATA(mesh->material))->data[1].data.envMap;
        Mtx envMtx;

        _rwDlTextureSet(envData->texture, 1);
        ProjectionMatrixInit(envMtx, objectLTM, envData->frame, -0.5f, 0.5f);
        GXLoadTexMtxImm(envMtx, GX_TEXMTX1, GX_MTX2x4);
        GXSetNumTexGens(3);
        GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
        GXSetTexCoordGen(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_NRM, GX_TEXMTX0);
        GXSetTexCoordGen(GX_TEXCOORD2, GX_TG_MTX2x4, GX_TG_NRM, GX_TEXMTX1);
    } else {
        GXSetNumTexGens(2);
        GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
        GXSetTexCoordGen(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_NRM, GX_TEXMTX0);
    }

    /* stage 0: the lit texture into register 0; the alpha is 1 minus the bump alpha */
    i = GX_TEVSTAGE0;
    GXSetTevOrder(i, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevKAlphaSel(i, GX_TEV_KASEL_1);
    GXSetTevColorIn(i, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, GX_CC_ZERO);
    GXSetTevColorOp(i, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVREG0);
    GXSetTevAlphaIn(i, GX_CA_KONST, GX_CA_ZERO, GX_CA_TEXA, GX_CA_ZERO);
    GXSetTevAlphaOp(i, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);

    /* stage 1: register 0 weighted by that alpha; the alpha is replaced by the bump alpha at the
     * offset coordinates */
    i++;
    indStage = i;
    GXSetTevOrder(i, GX_TEXCOORD1, GX_TEXMAP0, GX_COLOR_NULL);
    GXSetTevIndirect(i, GX_INDTEXSTAGE0, GX_ITF_8, GX_ITB_NONE, GX_ITM_OFF, GX_ITW_OFF, GX_ITW_OFF,
                     GX_TRUE, GX_FALSE, GX_ITBA_OFF);
    GXSetTevColorIn(i, GX_CC_ZERO, GX_CC_APREV, GX_CC_C0, GX_CC_ZERO);
    GXSetTevColorOp(i, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(i, GX_CA_TEXA, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
    GXSetTevAlphaOp(i, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);

    if (envMap) {
        MatFXEnvMapData *envData = &(*MATFXMATERIALGETDATA(mesh->material))->data[1].data.envMap;
        GXColor col;

        /* stage 2: adds register 0 weighted by the offset bump alpha; the alpha is the environment
         * map's weight */
        if (envData->coef < 1.0f) {
            col.a = 255.9f * envData->coef;
        } else {
            col.a = 255;
        }
        /* (sic) only the alpha of col is set, the one channel that stage 2 selects
         * (GX_TEV_KASEL_K0_A); red, green and blue are passed unset.
         * Matching workaround: setting them adds stores, so only portable builds clear them. See
         * cflags_game_guarded. */
#ifndef SHADOW_MATCHING
        col.r = 0;
        col.g = 0;
        col.b = 0;
#endif
        /* cppcheck-suppress [uninitvar, uninitStructMember] ; see above */
        GXSetTevKColor(GX_KCOLOR0, col);
        i++;
        GXSetTevOrder(i, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
        GXSetTevKAlphaSel(i, GX_TEV_KASEL_K0_A);
        GXSetTevColorIn(i, GX_CC_ZERO, GX_CC_APREV, GX_CC_C0, GX_CC_CPREV);
        GXSetTevColorOp(i, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        if (envData->useFrameBufferAlpha) {
            GXSetTevAlphaIn(i, GX_CA_ZERO, GX_CA_KONST, GX_CA_APREV, GX_CA_ZERO);
        } else {
            GXSetTevAlphaIn(i, GX_CA_KONST, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
        }
        GXSetTevAlphaOp(i, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);

        /* stage 3: the environment map added by that weight */
        i++;
        GXSetTevOrder(i, GX_TEXCOORD2, GX_TEXMAP1, GX_COLOR0A0);
        GXSetTevColorIn(i, GX_CC_ZERO, GX_CC_APREV, GX_CC_TEXC, GX_CC_CPREV);
        GXSetTevColorOp(i, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaIn(i, GX_CA_RASA, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
        GXSetTevAlphaOp(i, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    } else {
        /* stage 2: adds register 0 weighted by the offset bump alpha */
        i++;
        GXSetTevOrder(i, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
        GXSetTevColorIn(i, GX_CC_ZERO, GX_CC_APREV, GX_CC_C0, GX_CC_CPREV);
        GXSetTevColorOp(i, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaIn(i, GX_CA_RASA, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
        GXSetTevAlphaOp(i, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    }
    GXSetNumTevStages(i + 1);
    GXCallDisplayList(dList->data, dList->size);
    GXSetTevDirect(indStage);
}

void fn_804A457C(RpMesh *mesh, RpGameCubeDisplayList *dList, void *object, RwMatrix *ltm,
                 RpGameCubeRenderMesh *pipeData) {
    RpMultiTexture *multiTexture = fn_804A90C8(mesh->material, rwID_GAMECUBE);
    rpMatFXMaterialData *matFXData;

    if (multiTexture != NULL) {
        if (!lbl_805E32C8.channelDefault) {
            _rxGCChannelLightingSetup(pipeData);
            lbl_805E32C8.channelDefault = TRUE;
        }
        if (lbl_805E32C8.channelMaterial != mesh->material) {
            fn_804A2C90(pipeData, mesh->material);
            lbl_805E32C8.channelMaterial = mesh->material;
        }
        lbl_805E32C8.tevDefault = FALSE;
        fn_804A6A08(dList, mesh->material, object, pipeData, ltm);
        return;
    }

    matFXData = *MATFXMATERIALGETDATA(mesh->material);
    if (matFXData != NULL) {
        switch (matFXData->flags) {
        case rpMATFXEFFECTDUAL:
            fn_804A2F24(mesh, dList, pipeData);
            break;
        case rpMATFXEFFECTUVTRANSFORM:
            MeshRenderUVAnim(mesh, dList, pipeData);
            break;
        case rpMATFXEFFECTDUALUVTRANSFORM:
            fn_804A3308(mesh, dList, pipeData);
            break;
        case rpMATFXEFFECTENVMAP:
            fn_804A388C(mesh, dList, ltm, pipeData);
            break;
        case rpMATFXEFFECTBUMPMAP:
            fn_804A3DB0(mesh, dList, ltm, pipeData, FALSE);
            break;
        case rpMATFXEFFECTBUMPENVMAP:
            fn_804A3DB0(mesh, dList, ltm, pipeData, TRUE);
            break;
        default:
            MeshRenderStandard(mesh, dList, pipeData);
            break;
        }
    } else {
        MeshRenderStandard(mesh, dList, pipeData);
    }
}

/* Instances an atomic, with binormals and tangents in a vertex format that holds them when its
 * meshes' multi-texture effects need them */
RpAtomic *fn_804A5058(RpAtomic *atomic, RpGameCubeRenderMesh *pipeData) {
    if (fn_804A8478(pipeData)) {
        RwInt32 instOpt;
        RpGeometry *geom = atomic->geometry;
        RpGameCubeVertexFormat *vtxFmt = GAMECUBEVERTEXFORMAT(geom);

        if (vtxFmt == NULL) {
            RpGameCubeGeometrySetVtxFmt(geom, lbl_805F16B8);
            vtxFmt = lbl_805F16B8;
        }
        instOpt = RxGameCubePreInstanceGetOptimize();
        if (instOpt == 1) {
            RxGameCubePreInstanceSetOptimize(0);
        }
        atomic = _rxGCAtomicDefaultInstanceCallback(atomic, pipeData);
        if (instOpt == 1) {
            RxGameCubePreInstanceSetOptimize(1);
        }
        if (atomic != NULL) {
            fn_804A8120(pipeData, vtxFmt, geom->numVertices);
        }
        return atomic;
    }
    return _rxGCAtomicDefaultInstanceCallback(atomic, pipeData);
}

/* Reinstances an atomic, rebuilding its binormals and tangents when its vertices, normals or
 * texture coordinates changed or it is morphing */
RpAtomic *fn_804A5124(RpAtomic *atomic, RpGameCubeRenderMesh *pipeData) {
    RpGeometry *geometry = atomic->geometry;
    RpGameCubeVertexFormat *vtxFmt = GAMECUBEVERTEXFORMAT(geometry);
    RwBool regenNBTs = FALSE;

    if (vtxFmt != NULL && vtxFmt->normalNbt != 0 && (geometry->flags & rpGEOMETRYNORMALS)) {
        RwUInt32 locked =
            geometry->lockedSinceLastInst & (rpGEOMETRYLOCKPOLYGONS | rpGEOMETRYLOCKVERTICES |
                                             rpGEOMETRYLOCKNORMALS | rpGEOMETRYLOCKTEXCOORDS);
        RwUInt32 morph = geometry->numMorphTargets != 1 &&
                         (atomic->interpolator.flags & rpINTERPOLATORDIRTYINSTANCE);
        regenNBTs = locked || morph;
    }
    if (_rxGCAtomicDefaultReinstanceCallback(atomic, pipeData) == NULL) {
        return NULL;
    }
    if (regenNBTs) {
        fn_804A8120(pipeData, vtxFmt, geometry->numVertices);
    }
    return atomic;
}

/* Instances a world sector, with binormals and tangents when the world's vertex format holds
 * them */
RpWorldSector *fn_804A5204(RpWorldSector *sector, RpGameCubeRenderMesh *pipeData) {
    RpGameCubeVertexFormat *vtxFmt;

    if (_rxGCSectorDefaultInstanceCallback(sector, pipeData) == NULL) {
        return NULL;
    }
    vtxFmt = GAMECUBEWORLDVERTEXFORMAT(RwEngineInstance->curWorld);
    if (vtxFmt != NULL && vtxFmt->normalNbt != 0) {
        RwUInt32 numVerts = sector->numVertices;

        fn_804A8120(pipeData, vtxFmt, numVerts);
    }
    return sector;
}

/* Renders an atomic's or world sector's meshes with their material effects. A world sector whose
 * positions are fixed point is drawn relative to its box's corner, truncated toward zero to a
 * multiple of the fixed point step (x - fmod(x, step)). */
void *fn_804A5280(void *object, RpGameCubeRenderMesh *pipeData) {
    RwInt32 numMeshes;
    RpGameCubeInstanceData *vbHeader = (RpGameCubeInstanceData *)(pipeData->repEntry + 1);
    RpGameCubeDisplayList *dList = RPGAMECUBEINSTANCEDISPLAYLISTS(vbHeader);
    RpMesh *mesh;
    RwMatrix *ltm;
    RpGameCubeVertexFormat *vtxFmt;
    RwMatrix offsetMatrix;

    vbHeader->syncToken = _RwDlTokenCurrent;
    if (((RwObject *)object)->type == rpATOMIC) {
        ltm = RwFrameGetLTM(((RpAtomic *)object)->object.parent);
        vtxFmt = GAMECUBEVERTEXFORMAT(((RpAtomic *)object)->geometry);
    } else {
        vtxFmt = GAMECUBEWORLDVERTEXFORMAT(RwEngineInstance->curWorld);
        if (vtxFmt != NULL && vtxFmt->posType != GX_F32) {
            RwReal scale;
            RwReal recipScale;
            RwV3d *inf;

            RwMatrixSetIdentity(&offsetMatrix);
            scale = 1 << vtxFmt->posFrac;
            recipScale = 1.0f / scale;
            inf = &((RpWorldSector *)object)->tightBoundingBox.inf;
            offsetMatrix.pos.x = inf->x - (RwReal)fmod(inf->x, recipScale);
            offsetMatrix.pos.y = inf->y - (RwReal)fmod(inf->y, recipScale);
            offsetMatrix.pos.z = inf->z - (RwReal)fmod(inf->z, recipScale);
            ltm = &offsetMatrix;
        } else {
            ltm = NULL;
        }
    }

    _rwDlVtxFmtSetup(vtxFmt, pipeData);
    if (pipeData->geometryFlags & rpGEOMETRYNORMALS) {
        _rwDlTransformSetup(ltm, TRUE);
    } else {
        _rwDlTransformSetup(ltm, FALSE);
    }
    fn_804A2F08();

    numMeshes = pipeData->meshHeader->numMeshes;
    mesh = (RpMesh *)(pipeData->meshHeader + 1);
    while (numMeshes-- != 0) {
        fn_804A457C(mesh, dList, object, ltm, pipeData);
        dList++;
        mesh++;
    }
    return object;
}

RwBool fn_804A5494(void) {
    lbl_805F16B8 = RpGameCubeVtxFmtCreate();
    RpGameCubeVtxFmtSetNormal(lbl_805F16B8, rpF32, TRUE);
    lbl_805F16BC = _rpDlAtomicPipelineCreate(rpID_MATFXPLUGIN, rpMATFXATOMICPIPELINE, fn_804A5058,
                                             fn_804A5124, _rxGCAtomicDefaultLightingCallback,
                                             (RpGameCubeRenderCallBack)fn_804A5280);
    lbl_805F16C0 = _rpDlSectorPipelineCreate(rpID_MATFXPLUGIN, rpMATFXWORLDSECTORPIPELINE,
                                             fn_804A5204, NULL, _rxGCSectorDefaultLightingCallback,
                                             (RpGameCubeSectorCallBack)fn_804A5280);
    return TRUE;
}

RwBool fn_804A5524(void) {
    if (lbl_805F16B8 != NULL) {
        RpGameCubeVtxFmtDestroy(lbl_805F16B8);
        lbl_805F16B8 = NULL;
    }
    if (lbl_805F16BC != NULL) {
        _rxPipelineDestroy(lbl_805F16BC);
        lbl_805F16BC = NULL;
    }
    if (lbl_805F16C0 != NULL) {
        _rxPipelineDestroy(lbl_805F16C0);
        lbl_805F16C0 = NULL;
    }
    return TRUE;
}

RpAtomic *fn_804A558C(RpAtomic *atomic) {
    atomic->pipeline = lbl_805F16BC;
    return atomic;
}

RpWorldSector *fn_804A5598(RpWorldSector *sector) {
    sector->pipeline = lbl_805F16C0;
    return sector;
}

RwBool fn_804A55A4(MatFXDualData *dualData, RwInt32 renderState) {
    return TRUE;
}

RwTexture *fn_804A55AC(RwTexture *baseTexture, RwTexture *bumpTexture) {
    return fn_804A1A08(baseTexture, bumpTexture);
}
