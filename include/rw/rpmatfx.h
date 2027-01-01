#ifndef RW_RPMATFX_H
#define RW_RPMATFX_H

#include "rw/rpworld.h"
#include <dolphin/gx/GXStruct.h>
#include <dolphin/mtx.h>
#include "layout_check.h"

/* RenderWare material effects (plugin ID 0x120): up to two effects on a material (bump mapping,
 * environment mapping, a second texture pass, texture coordinate transforms), rendered for the
 * atomics and world sectors that enable them; and multi-texturing, a per-platform set of textures
 * on a material (plugin ID 0x12C) rendered by a named multi-texture effect, which effect
 * dictionaries keep. rwcore.h says where the names come from. */

#ifdef __cplusplus
extern "C" {
#endif

#define rpID_MATFXPLUGIN 0x120
#define rpID_MULTITEXPLUGIN 0x12C

/* the platforms a multi-texture effect or texture set can be for */
#define rpMTNUMPLATFORMS 10

/* The effects of a material (RpMatFXMaterialSetEffects), and the effect of each of its two slots */
typedef enum RpMatFXMaterialFlags {
    rpMATFXEFFECTNULL = 0,
    rpMATFXEFFECTBUMPMAP = 1,
    rpMATFXEFFECTENVMAP = 2,
    rpMATFXEFFECTBUMPENVMAP = 3, /* a bump map slot, then an environment map slot */
    rpMATFXEFFECTDUAL = 4,
    rpMATFXEFFECTUVTRANSFORM = 5,
    rpMATFXEFFECTDUALUVTRANSFORM = 6, /* a texture coordinate transform slot, then a dual slot */
    rpMATFXEFFECTMAX = 7,
    rpMATFXNUMEFFECTS = 6,
    rpMATFXFORCEENUMSIZEINT = 0x7FFFFFFF
} RpMatFXMaterialFlags;

/* A bump map */
typedef struct MatFXBumpMapData {
    /* 0x00 */ RwFrame *frame;         /* of the light direction */
    /* 0x04 */ RwTexture *texture;     /* rendered: the base texture with the bumps in its alpha */
    /* 0x08 */ RwTexture *bumpTexture; /* the bumps that texture is made from */
    /* 0x0C */ RwReal coef;            /* the bumpiness, negated */
    /* 0x10 */ RwReal invBumpWidth;    /* 1 / the width of texture */
} MatFXBumpMapData;
CHECK_SIZEOF(MatFXBumpMapData, 0x14);

/* An environment map: the frame it is projected from, its texture and how strongly it applies */
typedef struct MatFXEnvMapData {
    /* 0x00 */ RwFrame *frame;
    /* 0x04 */ RwTexture *texture;
    /* 0x08 */ RwReal coef;
    /* 0x0C */ RwBool useFrameBufferAlpha;
} MatFXEnvMapData;
CHECK_SIZEOF(MatFXEnvMapData, 0x10);

/* A second texture pass and how it blends with the first */
typedef struct MatFXDualData {
    /* 0x00 */ RwTexture *texture;
    /* 0x04 */ RwBlendFunction srcBlendMode;
    /* 0x08 */ RwBlendFunction dstBlendMode;
} MatFXDualData;
CHECK_SIZEOF(MatFXDualData, 0xC);

/* The texture coordinate transforms of the base and the dual texture pass */
typedef struct MatFXUVAnimData {
    /* 0x00 */ RwMatrix *baseTransform;
    /* 0x04 */ RwMatrix *dualTransform;
} MatFXUVAnimData;
CHECK_SIZEOF(MatFXUVAnimData, 0x8);

typedef union MatFXEffectUnion {
    MatFXBumpMapData bumpMap;
    MatFXEnvMapData envMap;
    MatFXDualData dual;
    MatFXUVAnimData uvAnim;
} MatFXEffectUnion;
CHECK_SIZEOF(MatFXEffectUnion, 0x14);

/* One effect slot of a material */
typedef struct MatFXEffectData {
    /* 0x00 */ MatFXEffectUnion data;
    /* 0x14 */ RpMatFXMaterialFlags flag; /* the slot's effect */
} MatFXEffectData;
CHECK_SIZEOF(MatFXEffectData, 0x18);

#define rpMATFXNUMSLOTS 2

/* The material effects of a material (from a free list) */
typedef struct rpMatFXMaterialData {
    /* 0x00 */ MatFXEffectData data[rpMATFXNUMSLOTS];
    /* 0x30 */ RpMatFXMaterialFlags flags; /* the material's effects */
} rpMatFXMaterialData;
CHECK_SIZEOF(rpMatFXMaterialData, 0x34);

extern RwInt32 MatFXMaterialDataOffset; /* material plugin offset */

/* the plugin data of a material: its effects, NULL until it has some */
#define MATFXMATERIALGETDATA(material)                                                             \
    RWPLUGINOFFSET(rpMatFXMaterialData *, material, MatFXMaterialDataOffset)

/* material effects textures in a stream: a flag, then the texture when it is set */
RwStream *_rpMatFXStreamWriteTexture(RwStream *stream, const RwTexture *texture);
RwStream *_rpMatFXStreamReadTexture(RwStream *stream, RwTexture **texture);
RwUInt32 _rpMatFXStreamSizeTexture(const RwTexture *texture);

/* makes the bumped texture of a bump map texture and a base texture (or none) */
RwTexture *_rpMatFXTextureMaskCreate(const RwTexture *baseTexture, const RwTexture *maskTexture);

/* attaches the plugin, with the GameCube multi-texturing; TRUE on success */
RwBool RpMatFXPluginAttach(void);

/* atomics and world sectors */
RpAtomic *RpMatFXAtomicEnableEffects(RpAtomic *atomic); /* enables its material effects */
RwBool RpMatFXAtomicQueryEffects(RpAtomic *atomic);     /* whether an atomic has material effects */
/* enables its material effects */
RpWorldSector *RpMatFXWorldSectorEnableEffects(RpWorldSector *worldSector);

/* materials */
RpMaterial *RpMatFXMaterialSetEffects(RpMaterial *material, RpMatFXMaterialFlags flags);
RpMatFXMaterialFlags RpMatFXMaterialGetEffects(const RpMaterial *material);
/* the bump map */
RpMaterial *RpMatFXMaterialSetBumpMapTexture(RpMaterial *material, RwTexture *bumpTexture);
RpMaterial *RpMatFXMaterialSetBumpMapFrame(RpMaterial *material, RwFrame *frame);
RpMaterial *RpMatFXMaterialSetBumpMapCoefficient(RpMaterial *material, RwReal coef);
RwTexture *RpMatFXMaterialGetBumpMapTexture(const RpMaterial *material);
RwFrame *RpMatFXMaterialGetBumpMapFrame(const RpMaterial *material);
RwReal RpMatFXMaterialGetBumpMapCoefficient(const RpMaterial *material);
/* the environment map */
RpMaterial *RpMatFXMaterialSetEnvMapTexture(RpMaterial *material, RwTexture *texture);
RpMaterial *RpMatFXMaterialSetEnvMapFrame(RpMaterial *material, RwFrame *frame);
RpMaterial *RpMatFXMaterialSetEnvMapFrameBufferAlpha(RpMaterial *material,
                                                     RwBool useFrameBufferAlpha);
RpMaterial *RpMatFXMaterialSetEnvMapCoefficient(RpMaterial *material, RwReal coef);
RwTexture *RpMatFXMaterialGetEnvMapTexture(const RpMaterial *material);
RwFrame *RpMatFXMaterialGetEnvMapFrame(const RpMaterial *material);
/* whether it uses the frame buffer alpha */
RwBool RpMatFXMaterialGetEnvMapFrameBufferAlpha(const RpMaterial *material);
RwReal RpMatFXMaterialGetEnvMapCoefficient(const RpMaterial *material);
/* the dual pass */
RpMaterial *RpMatFXMaterialSetDualTexture(RpMaterial *material, RwTexture *texture);
RpMaterial *RpMatFXMaterialSetDualBlendModes(RpMaterial *material, RwBlendFunction srcBlendMode,
                                             RwBlendFunction dstBlendMode);
RwTexture *RpMatFXMaterialGetDualTexture(const RpMaterial *material);
const RpMaterial *RpMatFXMaterialGetDualBlendModes(const RpMaterial *material,
                                                   RwBlendFunction *srcBlendMode,
                                                   RwBlendFunction *dstBlendMode);
/* the texture coordinate transforms */
RpMaterial *RpMatFXMaterialSetUVTransformMatrices(RpMaterial *material, RwMatrix *baseTransform,
                                                  RwMatrix *dualTransform);
const RpMaterial *RpMatFXMaterialGetUVTransformMatrices(const RpMaterial *material,
                                                        RwMatrix **baseTransform,
                                                        RwMatrix **dualTransform);

/* GameCube rendering */
void _rpDlMatFXStateCacheInit(void); /* resets the material effects render state */
/* renders a mesh with material effects */
void _rpDlMatFXMeshRender(RpMesh *mesh, RxGameCubeDisplayList *dList, void *object, RwMatrix *ltm,
                          RxGameCubePipeData *pipeData);
/* the vertex format of material effects geometries */
extern RpGameCubeVtxFmt *_rpGCMatFXVtxFmtNBT;
/* builds the binormals and tangents of a skinned geometry's render mesh */
void _rpGameCubeMTPipeDataCalcNBTs(RxGameCubePipeData *pipeData, RpGameCubeVtxFmt *vtxFmt,
                                   RwInt32 numVerts);
/* whether any of a render mesh's materials has a GameCube multi-texture effect that needs
 * binormals and tangents */
RwBool _rpGameCubeMTPipeDataQueryNBTs(RxGameCubePipeData *pipeData);

/* platform pipelines and render setup */
RwBool _rpMatFXPipelinesCreate(void);
RwBool _rpMatFXPipelinesDestroy(void); /* destroys them */
RpAtomic *_rpMatFXPipelineAtomicSetup(RpAtomic *atomic);
RpWorldSector *_rpMatFXPipelineWorldSectorSetup(RpWorldSector *worldSector);
RwBool _rpMatFXSetupDualRenderState(MatFXDualData *dualData, RwInt32 renderState);
/* the bumped texture made from a bump map texture and the material's texture */
RwTexture *_rpMatFXSetupBumpMapTexture(const RwTexture *baseTexture,
                                       const RwTexture *effectTexture);

#define rpMTEFFECTNAMELENGTH 32
#define rpMTEFFECTPATHLENGTH 256

/* A multi-texture effect (platform data follows it): it is in at most one effect dictionary */
typedef struct RpMTEffect {
    /* 0x00 */ RwPlatformID platformID; /* 0 for a dummy effect */
    /* 0x04 */ RwUInt32 refCount;
    /* 0x08 */ RwChar name[rpMTEFFECTNAMELENGTH];
    /* 0x28 */ RwLLLink dictLink;
} RpMTEffect;
CHECK_SIZEOF(RpMTEffect, 0x30);

/* A dictionary of multi-texture effects */
typedef struct RpMTEffectDict {
    /* 0x00 */ RwLinkList effectList;
    /* 0x08 */ RwLLLink dictListLink; /* in the list of all dictionaries */
} RpMTEffectDict;
CHECK_SIZEOF(RpMTEffectDict, 0x10);

#define MTEFFECTFROMDICTLINK(link)                                                                 \
    ((const RpMTEffect *)((const RwUInt8 *)(link) - offsetof(RpMTEffect, dictLink)))
#define MTEFFECTDICTFROMLINK(link)                                                                 \
    ((const RpMTEffectDict *)((const RwUInt8 *)(link) - offsetof(RpMTEffectDict, dictListLink)))

/* a platform's multi-texture effect callbacks */
typedef void (*rpMTEffectDestroyCallBack)(RpMTEffect *effect);
typedef RpMTEffect *(*rpMTEffectStreamReadCallBack)(RwStream *stream, RwPlatformID platformID,
                                                    RwUInt32 version, RwUInt32 length);
typedef const RpMTEffect *(*rpMTEffectStreamWriteCallBack)(const RpMTEffect *effect,
                                                           RwStream *stream);
typedef RwInt32 (*rpMTEffectStreamGetSizeCallBack)(const RpMTEffect *effect);

/* The multi-texturing globals in the engine */
typedef struct rpMultiTextureGlobals {
    /* 0x00 */ RwLinkList dictList;         /* the effect dictionaries */
    /* 0x08 */ RpMTEffectDict *currentDict; /* effects are created in and found in it */
    /* 0x0C */ RwUInt32 pathSize;
    /* 0x10 */ RwChar *path;     /* where effects that are not in a dictionary are read from */
    /* 0x14 */ RwChar *fileName; /* the path and an effect's name */
} rpMultiTextureGlobals;
CHECK_SIZEOF(rpMultiTextureGlobals, 0x18);

extern RwModuleInfo _rpMultiTextureModule;

#define MULTITEXTUREGLOBALS()                                                                      \
    RWPLUGINOFFSET(rpMultiTextureGlobals, RwEngineInstance, _rpMultiTextureModule.globalsOffset)
#define MULTITEXTUREGLOBAL(var) (MULTITEXTUREGLOBALS()->var)

/* multi-texture effects */
RwBool _rpMTEffectSystemInit(void); /* initializes the platforms' callbacks */
RwBool _rpMTEffectRegisterPlatform(
    RwPlatformID platformID, rpMTEffectStreamReadCallBack streamRead,
    rpMTEffectStreamWriteCallBack streamWrite, rpMTEffectStreamGetSizeCallBack streamGetSize,
    rpMTEffectDestroyCallBack destroy); /* registers a platform's callbacks */
RwBool _rpMTEffectOpen(void);           /* opens the effect dictionaries */
RwBool _rpMTEffectClose(void);          /* closes them */
/* initializes a new effect with one reference, adding it to the current dictionary */
RpMTEffect *_rpMTEffectInit(RpMTEffect *effect, RwPlatformID platformID);
RpMTEffectDict *RpMTEffectDictCreate(void);       /* creates a dictionary */
void RpMTEffectDictDestroy(RpMTEffectDict *dict); /* destroys a dictionary */
RpMTEffectDict *RpMTEffectDictAddEffect(RpMTEffectDict *dict, RpMTEffect *effect);
/* removes an effect from its dictionary */
RpMTEffect *RpMTEffectDictRemoveEffect(RpMTEffect *effect);
RpMTEffect *RpMTEffectDictFindNamedEffect(const RpMTEffectDict *dict, const RwChar *name);
RpMTEffect *RpMTEffectCreateDummy(void);    /* creates an effect for no platform */
void RpMTEffectDestroy(RpMTEffect *effect); /* releases a reference, destroying it with the last */
/* finds an effect by name, reading it from the effect path when no dictionary has it; adds a
 * reference */
RpMTEffect *RpMTEffectStreamRead(RwStream *stream);
RpMTEffect *RpMTEffectFind(RwChar *name);
RpMTEffect *RpMTEffectSetName(RpMTEffect *effect, RwChar *name);
RpMTEffect *RpMTEffectAddRef(RpMTEffect *effect); /* adds a reference */

#define rpMULTITEXTUREMAXTEXTURES 8

/* A platform's multi-texture material plugin */
typedef struct rpMultiTextureRegEntry {
    /* 0x00 */ RwPlatformID platformID;
    /* 0x04 */ RwUInt32 pluginID;       /* 0 while the platform has none */
    /* 0x08 */ RwUInt32 materialOffset; /* of a material's texture set for the platform */
    /* 0x0C */ RwUInt32 extensionSize;  /* the bytes of platform data after each texture set */
} rpMultiTextureRegEntry;
CHECK_SIZEOF(rpMultiTextureRegEntry, 0x10);

/* A material's textures for a platform and the effect that renders them; the platform's data
 * follows it */
typedef struct RpMultiTexture {
    /* 0x00 */ rpMultiTextureRegEntry *regEntry;
    /* 0x04 */ RwUInt32 numTextures;
    /* 0x08 */ RwTexture *textures[rpMULTITEXTUREMAXTEXTURES];
    /* 0x28 */ RwUInt8 coordMap[rpMULTITEXTUREMAXTEXTURES]; /* each texture's coordinate set */
    /* 0x30 */ RpMTEffect *effect;
    /* 0x34 */ void *extension; /* NULL for none */
} RpMultiTexture;
CHECK_SIZEOF(RpMultiTexture, 0x38);

/* multi-texturing */
RwBool _rpMultiTexturePluginAttach(void);
/* registers a platform's material plugin with extensionSize bytes of platform data */
RwBool _rpMaterialRegisterMultiTexturePlugin(RwPlatformID platformID, RwUInt32 pluginID,
                                             RwUInt32 extensionSize);
RpMultiTexture *RpMultiTextureSetEffect(RpMultiTexture *multiTexture, RpMTEffect *effect);
RpMTEffect *RpMultiTextureGetEffect(const RpMultiTexture *multiTexture);
RpMultiTexture *RpMultiTextureSetTexture(RpMultiTexture *multiTexture, RwUInt32 index,
                                         RwTexture *texture);
RwTexture *RpMultiTextureGetTexture(const RpMultiTexture *multiTexture, RwUInt32 index);
RpMultiTexture *RpMultiTextureSetCoords(RpMultiTexture *multiTexture, RwUInt32 index,
                                        RwUInt32 texCoordIndex);
/* the coordinate set */
RwUInt32 RpMultiTextureGetCoords(const RpMultiTexture *multiTexture, RwUInt32 index);
/* a material's texture set for a platform, or NULL */
RpMultiTexture *RpMaterialGetMultiTexture(const RpMaterial *material, RwPlatformID platformID);

#define rpID_GCNMATPLUGIN 0x129

/* GameCube: the frames whose matrix a texture matrix of an effect is combined with */
typedef enum RpGameCubeTexFrameID {
    rpGAMECUBETEXFRAME_NONE = 0,
    rpGAMECUBETEXFRAME_OBJECT = 1,
    rpGAMECUBETEXFRAME_WORLD = 2,  /* the object's LTM */
    rpGAMECUBETEXFRAME_CAMERA = 3, /* the camera's view */
    rpGAMECUBETEXFRAME_MISC0 = 16, /* the first of the engine plugin's frames */
    rpGAMECUBETEXFRAME_MISC1 = 17,
    rpGAMECUBETEXFRAME_MISC2 = 18,
    rpGAMECUBETEXFRAME_MISC3 = 19,
    rpGAMECUBETEXFRAME_MISCMAX = 47,
    rpGAMECUBETEXFRAME_FORCEENUMSIZEINT = 0x7FFFFFFF
} RpGameCubeTexFrameID;

/* GameCube: the kinds of texture coordinate generator, with GX's values (GXTexGenType) */
typedef enum RpGXTexGenType {
    rpGX_TG_MTX3x4 = 0,
    rpGX_TG_MTX2x4 = 1,
    rpGX_TG_BUMP0 = 2,
    rpGX_TG_BUMP1 = 3,
    rpGX_TG_BUMP2 = 4,
    rpGX_TG_BUMP3 = 5,
    rpGX_TG_BUMP4 = 6,
    rpGX_TG_BUMP5 = 7,
    rpGX_TG_BUMP6 = 8,
    rpGX_TG_BUMP7 = 9,
    rpGX_TG_SRTG = 10
} RpGXTexGenType;

/* GameCube: the sources of texture coordinate generators, with GX's values (GXTexGenSrc) */
typedef enum RpGXTexGenSrc {
    rpGX_TG_POS = 0,
    rpGX_TG_NRM = 1,
    rpGX_TG_BINRM = 2,
    rpGX_TG_TANGENT = 3,
    rpGX_TG_TEX0 = 4,
    rpGX_TG_TEX1 = 5,
    rpGX_TG_TEX2 = 6,
    rpGX_TG_TEX3 = 7,
    rpGX_TG_TEX4 = 8,
    rpGX_TG_TEX5 = 9,
    rpGX_TG_TEX6 = 10,
    rpGX_TG_TEX7 = 11,
    rpGX_TG_TEXCOORD0 = 12,
    rpGX_TG_TEXCOORD1 = 13,
    rpGX_TG_TEXCOORD2 = 14,
    rpGX_TG_TEXCOORD3 = 15,
    rpGX_TG_TEXCOORD4 = 16,
    rpGX_TG_TEXCOORD5 = 17,
    rpGX_TG_TEXCOORD6 = 18,
    rpGX_TG_COLOR0 = 19,
    rpGX_TG_COLOR1 = 20
} RpGXTexGenSrc;

/* GameCube: the texture coordinates, with GX's values (GXTexCoordID) */
typedef enum RpGXTexCoordID {
    rpGX_TEXCOORD0 = 0,
    rpGX_TEXCOORD1 = 1,
    rpGX_TEXCOORD2 = 2,
    rpGX_TEXCOORD3 = 3,
    rpGX_TEXCOORD4 = 4,
    rpGX_TEXCOORD5 = 5,
    rpGX_TEXCOORD6 = 6,
    rpGX_TEXCOORD7 = 7,
    rpGX_MAX_TEXCOORD = 8,
    rpGX_TEXCOORD_NULL = 255
} RpGXTexCoordID;

/* GameCube: the texture maps, with GX's values (GXTexMapID) */
typedef enum RpGXTexMapID {
    rpGX_TEXMAP0 = 0,
    rpGX_TEXMAP1 = 1,
    rpGX_TEXMAP2 = 2,
    rpGX_TEXMAP3 = 3,
    rpGX_TEXMAP4 = 4,
    rpGX_TEXMAP5 = 5,
    rpGX_TEXMAP6 = 6,
    rpGX_TEXMAP7 = 7,
    rpGX_MAX_TEXMAP = 8,
    rpGX_TEXMAP_NULL = 255,
    rpGX_TEX_DISABLE = 256
} RpGXTexMapID;

/* GameCube: the colour channels, with GX's values (GXChannelID) */
typedef enum RpGXChannelID {
    rpGX_COLOR0 = 0,
    rpGX_COLOR1 = 1,
    rpGX_ALPHA0 = 2,
    rpGX_ALPHA1 = 3,
    rpGX_COLOR0A0 = 4,
    rpGX_COLOR1A1 = 5,
    rpGX_COLOR_ZERO = 6,
    rpGX_ALPHA_BUMP = 7,
    rpGX_ALPHA_BUMPN = 8,
    rpGX_COLOR_NULL = 255
} RpGXChannelID;

/* GameCube: the colour inputs of a TEV stage, with GX's values (GXTevColorArg) */
typedef enum RpGXTevColorArg {
    rpGX_CC_CPREV = 0,
    rpGX_CC_APREV = 1,
    rpGX_CC_C0 = 2,
    rpGX_CC_A0 = 3,
    rpGX_CC_C1 = 4,
    rpGX_CC_A1 = 5,
    rpGX_CC_C2 = 6,
    rpGX_CC_A2 = 7,
    rpGX_CC_TEXC = 8,
    rpGX_CC_TEXA = 9,
    rpGX_CC_RASC = 10,
    rpGX_CC_RASA = 11,
    rpGX_CC_ONE = 12,
    rpGX_CC_HALF = 13,
    rpGX_CC_KONST = 14,
    rpGX_CC_ZERO = 15
} RpGXTevColorArg;

/* GameCube: the alpha inputs of a TEV stage, with GX's values (GXTevAlphaArg) */
typedef enum RpGXTevAlphaArg {
    rpGX_CA_APREV = 0,
    rpGX_CA_A0 = 1,
    rpGX_CA_A1 = 2,
    rpGX_CA_A2 = 3,
    rpGX_CA_TEXA = 4,
    rpGX_CA_RASA = 5,
    rpGX_CA_KONST = 6,
    rpGX_CA_ZERO = 7
} RpGXTevAlphaArg;

/* GameCube: the operations of a TEV stage, with GX's values (GXTevOp) */
typedef enum RpGXTevOp {
    rpGX_TEV_ADD = 0,
    rpGX_TEV_SUB = 1,
    rpGX_TEV_COMP_R8_GT = 8,
    rpGX_TEV_COMP_R8_EQ = 9,
    rpGX_TEV_COMP_GR16_GT = 10,
    rpGX_TEV_COMP_GR16_EQ = 11,
    rpGX_TEV_COMP_BGR24_GT = 12,
    rpGX_TEV_COMP_BGR24_EQ = 13,
    rpGX_TEV_COMP_RGB8_GT = 14,
    rpGX_TEV_COMP_RGB8_EQ = 15,
    rpGX_TEV_COMP_A8_GT = 14,
    rpGX_TEV_COMP_A8_EQ = 15
} RpGXTevOp;

/* GameCube: what a TEV stage adds, with GX's values (GXTevBias) */
typedef enum RpGXTevBias {
    rpGX_TB_ZERO = 0,
    rpGX_TB_ADDHALF = 1,
    rpGX_TB_SUBHALF = 2,
    rpGX_MAX_TEVBIAS = 3
} RpGXTevBias;

/* GameCube: what a TEV stage scales by, with GX's values (GXTevScale) */
typedef enum RpGXTevScale {
    rpGX_CS_SCALE_1 = 0,
    rpGX_CS_SCALE_2 = 1,
    rpGX_CS_SCALE_4 = 2,
    rpGX_CS_DIVIDE_2 = 3,
    rpGX_MAX_TEVSCALE = 4
} RpGXTevScale;

/* GameCube: the TEV registers, with GX's values (GXTevRegID) */
typedef enum RpGXTevRegID {
    rpGX_TEVPREV = 0,
    rpGX_TEVREG0 = 1,
    rpGX_TEVREG1 = 2,
    rpGX_TEVREG2 = 3,
    rpGX_MAX_TEVREG = 4
} RpGXTevRegID;

/* GameCube: the constant colours of a TEV stage, with GX's values (GXTevKColorSel) */
typedef enum RpGXTevKColorSel {
    rpGX_TEV_KCSEL_1 = 0,
    rpGX_TEV_KCSEL_7_8 = 1,
    rpGX_TEV_KCSEL_3_4 = 2,
    rpGX_TEV_KCSEL_5_8 = 3,
    rpGX_TEV_KCSEL_1_2 = 4,
    rpGX_TEV_KCSEL_3_8 = 5,
    rpGX_TEV_KCSEL_1_4 = 6,
    rpGX_TEV_KCSEL_1_8 = 7,
    rpGX_TEV_KCSEL_K0 = 12,
    rpGX_TEV_KCSEL_K1 = 13,
    rpGX_TEV_KCSEL_K2 = 14,
    rpGX_TEV_KCSEL_K3 = 15,
    rpGX_TEV_KCSEL_K0_R = 16,
    rpGX_TEV_KCSEL_K1_R = 17,
    rpGX_TEV_KCSEL_K2_R = 18,
    rpGX_TEV_KCSEL_K3_R = 19,
    rpGX_TEV_KCSEL_K0_G = 20,
    rpGX_TEV_KCSEL_K1_G = 21,
    rpGX_TEV_KCSEL_K2_G = 22,
    rpGX_TEV_KCSEL_K3_G = 23,
    rpGX_TEV_KCSEL_K0_B = 24,
    rpGX_TEV_KCSEL_K1_B = 25,
    rpGX_TEV_KCSEL_K2_B = 26,
    rpGX_TEV_KCSEL_K3_B = 27,
    rpGX_TEV_KCSEL_K0_A = 28,
    rpGX_TEV_KCSEL_K1_A = 29,
    rpGX_TEV_KCSEL_K2_A = 30,
    rpGX_TEV_KCSEL_K3_A = 31
} RpGXTevKColorSel;

/* GameCube: the constant alphas of a TEV stage, with GX's values (GXTevKAlphaSel) */
typedef enum RpGXTevKAlphaSel {
    rpGX_TEV_KASEL_1 = 0,
    rpGX_TEV_KASEL_7_8 = 1,
    rpGX_TEV_KASEL_3_4 = 2,
    rpGX_TEV_KASEL_5_8 = 3,
    rpGX_TEV_KASEL_1_2 = 4,
    rpGX_TEV_KASEL_3_8 = 5,
    rpGX_TEV_KASEL_1_4 = 6,
    rpGX_TEV_KASEL_1_8 = 7,
    rpGX_TEV_KASEL_K0_R = 16,
    rpGX_TEV_KASEL_K1_R = 17,
    rpGX_TEV_KASEL_K2_R = 18,
    rpGX_TEV_KASEL_K3_R = 19,
    rpGX_TEV_KASEL_K0_G = 20,
    rpGX_TEV_KASEL_K1_G = 21,
    rpGX_TEV_KASEL_K2_G = 22,
    rpGX_TEV_KASEL_K3_G = 23,
    rpGX_TEV_KASEL_K0_B = 24,
    rpGX_TEV_KASEL_K1_B = 25,
    rpGX_TEV_KASEL_K2_B = 26,
    rpGX_TEV_KASEL_K3_B = 27,
    rpGX_TEV_KASEL_K0_A = 28,
    rpGX_TEV_KASEL_K1_A = 29,
    rpGX_TEV_KASEL_K2_A = 30,
    rpGX_TEV_KASEL_K3_A = 31
} RpGXTevKAlphaSel;

/* GameCube: the indirect stages, with GX's values (GXIndTexStageID) */
typedef enum RpGXIndTexStageID {
    rpGX_INDTEXSTAGE0 = 0,
    rpGX_INDTEXSTAGE1 = 1,
    rpGX_INDTEXSTAGE2 = 2,
    rpGX_INDTEXSTAGE3 = 3
} RpGXIndTexStageID;

/* GameCube: the formats of indirect textures, with GX's values (GXIndTexFormat) */
typedef enum RpGXIndTexFormat {
    rpGX_ITF_8 = 0,
    rpGX_ITF_5 = 1,
    rpGX_ITF_4 = 2,
    rpGX_ITF_3 = 3
} RpGXIndTexFormat;

/* GameCube: the components that an indirect stage biases, with GX's values (GXIndTexBiasSel) */
typedef enum RpGXIndTexBiasSel {
    rpGX_ITB_NONE = 0,
    rpGX_ITB_S = 1,
    rpGX_ITB_T = 2,
    rpGX_ITB_ST = 3,
    rpGX_ITB_U = 4,
    rpGX_ITB_SU = 5,
    rpGX_ITB_TU = 6,
    rpGX_ITB_STU = 7
} RpGXIndTexBiasSel;

/* GameCube: the indirect texture matrices, with GX's values (GXIndTexMtxID) */
typedef enum RpGXIndTexMtxID {
    rpGX_ITM_OFF = 0,
    rpGX_ITM_0 = 1,
    rpGX_ITM_1 = 2,
    rpGX_ITM_2 = 3,
    rpGX_ITM_S0 = 5,
    rpGX_ITM_S1 = 6,
    rpGX_ITM_S2 = 7,
    rpGX_ITM_T0 = 9,
    rpGX_ITM_T1 = 10,
    rpGX_ITM_T2 = 11
} RpGXIndTexMtxID;

/* GameCube: how an indirect stage wraps coordinates, with GX's values (GXIndTexWrap) */
typedef enum RpGXIndTexWrap {
    rpGX_ITW_OFF = 0,
    rpGX_ITW_256 = 1,
    rpGX_ITW_128 = 2,
    rpGX_ITW_64 = 3,
    rpGX_ITW_32 = 4,
    rpGX_ITW_16 = 5,
    rpGX_ITW_0 = 6
} RpGXIndTexWrap;

/* GameCube: the component that is an indirect stage's alpha, with GX's values (GXIndTexAlphaSel) */
typedef enum RpGXIndTexAlphaSel {
    rpGX_ITBA_OFF = 0,
    rpGX_ITBA_S = 1,
    rpGX_ITBA_T = 2,
    rpGX_ITBA_U = 3
} RpGXIndTexAlphaSel;

/* GameCube: the scales of indirect texture coordinates, with GX's values (GXIndTexScale) */
typedef enum RpGXIndTexScale {
    rpGX_ITS_1 = 0,
    rpGX_ITS_2 = 1,
    rpGX_ITS_4 = 2,
    rpGX_ITS_8 = 3,
    rpGX_ITS_16 = 4,
    rpGX_ITS_32 = 5,
    rpGX_ITS_64 = 6,
    rpGX_ITS_128 = 7,
    rpGX_ITS_256 = 8
} RpGXIndTexScale;

/* GameCube multi-texture effect flags (inferred) */
#define rpMTGCNEFFECTTEVCOLORS 0x01 /* sets the TEV colour registers */
#define rpMTGCNEFFECTKCOLORS 0x02   /* sets the TEV constant colours */
#define rpMTGCNEFFECTBLEND 0x04     /* sets the blend modes */
#define rpMTGCNEFFECTALPHATEST 0x08 /* draws with the cached alpha compare, else as opaque */
#define rpMTGCNEFFECTCOLOR0 0x10    /* stages that use a colour channel use channel 0 */
#define rpMTGCNEFFECTENVMATRIX 0x20 /* loads texture matrix 0 with an environment projection */

/* a stage, texture coordinate generator or indirect stage that is skipped (inferred) */
#define rpMTGCNDISABLED 0x1

/* texture coordinate generator flags (inferred) */
#define rpMTGCNTEXGENNORMALIZE 0x2     /* normalizes the coordinates before the post-transform */
#define rpMTGCNTEXGENSCALEMANUALLY 0x4 /* scales the coordinates by the generator's scale */

/* texture matrix flags (inferred) */
#define rpMTGCNTEXMTX2X4 0x1         /* loaded as GX_MTX2x4, else GX_MTX3x4 */
#define rpMTGCNTEXMTXTRANSLATION 0x2 /* keeps the source's translation */

/* A texture coordinate generator of a GameCube effect (GXSetTexCoordGen2) */
typedef struct RpGameCubeTexGen {
    /* 0x00 */ RwUInt32 flags; /* rpMTGCNDISABLED, rpMTGCNTEXGEN* */
    /* 0x04 */ RpGXTexGenType func;
    /* 0x08 */ RpGXTexGenSrc srcParam; /* texture coordinates follow the material's sets */
    /* 0x0C */ RwUInt32 mtx;
    /* 0x10 */ RwUInt32 postMtx;
    /* 0x14 */ RwUInt16 scaleS;
    /* 0x16 */ RwUInt16 scaleT;
} RpGameCubeTexGen;
CHECK_SIZEOF_GC(RpGameCubeTexGen, 0x18);

/* How a TEV stage of a GameCube effect combines colours and alphas: the four inputs of each, the
 * operation, the register that takes the result and the constant colour and alpha */
typedef struct RpGameCubeTevOp {
    /* 0x00 */ RpGXTevColorArg colorA;
    /* 0x04 */ RpGXTevColorArg colorB;
    /* 0x08 */ RpGXTevColorArg colorC;
    /* 0x0C */ RpGXTevColorArg colorD;
    /* 0x10 */ RpGXTevAlphaArg alphaA;
    /* 0x14 */ RpGXTevAlphaArg alphaB;
    /* 0x18 */ RpGXTevAlphaArg alphaC;
    /* 0x1C */ RpGXTevAlphaArg alphaD;
    /* 0x20 */ RpGXTevOp colorOp;
    /* 0x24 */ RpGXTevBias colorBias;
    /* 0x28 */ RpGXTevScale colorScale;
    /* 0x2C */ RwUInt8 colorClamp;
    /* 0x30 */ RpGXTevRegID colorOutReg;
    /* 0x34 */ RpGXTevOp alphaOp;
    /* 0x38 */ RpGXTevBias alphaBias;
    /* 0x3C */ RpGXTevScale alphaScale;
    /* 0x40 */ RwUInt8 alphaClamp;
    /* 0x44 */ RpGXTevRegID alphaOutReg;
    /* 0x48 */ RpGXTevKColorSel colorSel;
    /* 0x4C */ RpGXTevKAlphaSel alphaSel;
} RpGameCubeTevOp;
CHECK_SIZEOF_GC(RpGameCubeTevOp, 0x50);

/* A TEV stage of a GameCube effect */
typedef struct RpGameCubeTevStage {
    /* 0x00 */ RpGameCubeTevOp op;
    /* 0x50 */ RpGXTexCoordID texCoordID;
    /* 0x54 */ RpGXTexMapID texMapID;
    /* 0x58 */ RpGXChannelID channelID;
    /* 0x5C */ RwUInt32 flags;    /* rpMTGCNDISABLED */
    /* 0x60 */ RwUInt32 indirect; /* the packed indirect stage setup, or 0 for a direct stage */
} RpGameCubeTevStage;
CHECK_SIZEOF_GC(RpGameCubeTevStage, 0x64);

/* A texture matrix of a GameCube effect, applied after the matrix of its source */
typedef struct RpGameCubeTexMtx {
    /* 0x00 */ RwUInt32 offset;
    /* 0x04 */ RpGameCubeTexFrameID refFrame; /* see GetTexFrameMatrix */
    /* 0x08 */ RwUInt32 flags;                /* rpMTGCNTEXMTX* */
    /* 0x0C */ RwReal data[3][4];
} RpGameCubeTexMtx;
CHECK_SIZEOF(RpGameCubeTexMtx, 0x3C);

/* An indirect texture matrix of a GameCube effect, applied after the matrix of its source */
typedef struct RpGameCubeIndMtx {
    /* 0x00 */ RpGXIndTexMtxID id;
    /* 0x04 */ RpGameCubeTexFrameID refFrame;
    /* 0x08 */ RwUInt32 flags;
    /* 0x0C */ RwReal data[2][3];
    /* 0x24 */ RwInt32 scale;
} RpGameCubeIndMtx;
CHECK_SIZEOF(RpGameCubeIndMtx, 0x28);

/* An indirect texture stage of a GameCube effect */
typedef struct RpGameCubeIndStage {
    /* 0x00 */ RwUInt32 flags; /* rpMTGCNDISABLED */
    /* 0x04 */ RpGXTexCoordID texCoordID;
    /* 0x08 */ RpGXTexMapID texMapID;
    /* 0x0C */ RpGXIndTexScale scaleS;
    /* 0x10 */ RpGXIndTexScale scaleT;
} RpGameCubeIndStage;
CHECK_SIZEOF_GC(RpGameCubeIndStage, 0x14);

/* GameCube: the colour of a TEV register, which may lie outside a byte's range (GXColorS10) */
typedef struct RpGXColorS10 {
    /* 0x0 */ RwInt16 r;
    /* 0x2 */ RwInt16 g;
    /* 0x4 */ RwInt16 b;
    /* 0x6 */ RwInt16 a;
} RpGXColorS10;
CHECK_SIZEOF(RpGXColorS10, 0x8);

/* The GameCube data of a multi-texture effect: the GX state it renders with. The arrays follow the
 * effect, which a GameCube effect is allocated with. */
typedef struct RpGameCubeMTConfig {
    /* 0x00 */ RwUInt32 flags;        /* rpMTGCNEFFECT* */
    /* 0x04 */ RwUInt8 maxNumTexGens; /* the arrays' sizes */
    /* 0x05 */ RwUInt8 maxNumTevStages;
    /* 0x06 */ RwUInt8 maxNumTexMtx;
    /* 0x07 */ RwUInt8 maxNumIndStages;
    /* 0x08 */ RwUInt8 maxNumIndMtx;
    /* 0x09 */ RwUInt8 numTexGens;
    /* 0x0A */ RwUInt8 numTevStages;
    /* 0x0B */ RwUInt8 numTexMtx;
    /* 0x0C */ RwUInt8 numIndStages;
    /* 0x0D */ RwUInt8 numIndMtx;
    /* 0x0E */ RpGXColorS10 reg[4]; /* registers 0 to 2, then the previous register */
    /* 0x2E */ RwRGBA kreg[4];      /* the constant colours */
    /* 0x40 */ RpGameCubeTexMtx *texMtx;
    /* 0x44 */ RpGameCubeTexGen *texGens;
    /* 0x48 */ RpGameCubeIndMtx *indMtx;
    /* 0x4C */ RpGameCubeIndStage *indStages;
    /* 0x50 */ RpGameCubeTevStage *tevStages;
    /* 0x54 */ RwBlendFunction srcBlend;
    /* 0x58 */ RwBlendFunction destBlend;
} RpGameCubeMTConfig;
CHECK_SIZEOF(RpGameCubeMTConfig, 0x5C);

/* A GameCube multi-texture effect (name inferred) */
typedef struct RpMTEffectGameCube {
    /* 0x00 */ RpMTEffect effect;
    /* 0x30 */ RpGameCubeMTConfig data;
} RpMTEffectGameCube;
CHECK_SIZEOF(RpMTEffectGameCube, 0x8C);

/* The fields of a TEV stage's packed indirect setup (GXSetTevIndirect) */
typedef struct RpGameCubeTevInd {
    /* 0x00 */ RpGXIndTexStageID indStage;
    /* 0x04 */ RpGXIndTexFormat format;
    /* 0x08 */ RpGXIndTexBiasSel biasSel;
    /* 0x0C */ RpGXIndTexMtxID matrixSel;
    /* 0x10 */ RpGXIndTexWrap wrapS;
    /* 0x14 */ RpGXIndTexWrap wrapT;
    /* 0x18 */ RwUInt8 addPrev;
    /* 0x19 */ RwUInt8 utcLod;
    /* 0x1C */ RpGXIndTexAlphaSel alphaSel;
} RpGameCubeTevInd;
CHECK_SIZEOF_GC(RpGameCubeTevInd, 0x20);

/* Called before or after a material is rendered with its GameCube effect (name inferred) */
typedef void (*MTGameCubeRenderCallBack)(RpMaterial *material, RpAtomic *atomic,
                                         RxGameCubePipeData *renderMesh, void *data);

/* The GameCube data of a multi-texture material */
typedef struct rpMultiTextureGameCubeExt {
    /* 0x0 */ MTGameCubeRenderCallBack preRenderCallBack;
    /* 0x4 */ MTGameCubeRenderCallBack postRenderCallBack;
    /* 0x8 */ void *callBackData;
} rpMultiTextureGameCubeExt;
CHECK_SIZEOF(rpMultiTextureGameCubeExt, 0xC);

/* GameCube multi-texture effects */
RwBool _rpGameCubeMTDataPluginAttach(void); /* registers the GameCube effect callbacks */
/* creates a GameCube effect with room for the stages, generators and matrices */
RpMTEffect *RpGameCubeMTEffectCreate(RwUInt32 numTevStages, RwUInt32 numTexGens, RwUInt32 numTexMtx,
                                     RwUInt32 numIndStages, RwUInt32 numIndMtx);
RpGameCubeMTConfig *RpGameCubeMTEffectGetConfig(RpMTEffect *effect); /* its GameCube data */
/* unpacks a TEV stage's indirect setup */
void RpGameCubeTevIndUnpack(RpGameCubeTevInd *data, RwUInt32 *pkData);
RwBool _rpGameCubeMTPipePluginAttach(void); /* registers the GameCube engine plugin */

/* renders a mesh with its material's GameCube multi-texture effect */
void _rpGameCubeMTMeshRenderCallBack(RxGameCubeDisplayList *dList, RpMaterial *material,
                                     void *object, RxGameCubePipeData *pipeData,
                                     RwMatrix *objectLTM);
RwBool _rpMultiTexturePlatformPluginsAttach(void); /* attaches the GameCube multi-texturing */

#ifdef __cplusplus
}
#endif

#endif
