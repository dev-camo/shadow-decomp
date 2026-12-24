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
 * dictionaries keep. Names follow RenderWare's conventions; those that the stream format, plugin
 * IDs and code do not establish are inferred. */

#ifdef __cplusplus
extern "C" {
#endif

#define rpID_MATFXPLUGIN 0x120
#define rpID_MULTITEXPLUGIN 0x12C

/* the platforms a multi-texture effect or texture set can be for */
#define rpMTNUMPLATFORMS 10

/* The effects of a material (RpMatFXMaterialSetEffects), and the effect of each of its two slots */
#define rpMATFXEFFECTNULL 0
#define rpMATFXEFFECTBUMPMAP 1
#define rpMATFXEFFECTENVMAP 2
#define rpMATFXEFFECTBUMPENVMAP 3 /* a bump map slot, then an environment map slot */
#define rpMATFXEFFECTDUAL 4
#define rpMATFXEFFECTUVTRANSFORM 5
#define rpMATFXEFFECTDUALUVTRANSFORM 6 /* a texture coordinate transform slot, then a dual slot */

/* A bump map: the texture, the texture with the bumps in its alpha that is rendered, the frame of
 * the light direction and the bumpiness (stored negated) */
typedef struct MatFXBumpMapData {
    /* 0x00 */ RwFrame *frame;
    /* 0x04 */ RwTexture *bumpedTexture;
    /* 0x08 */ RwTexture *texture;
    /* 0x0C */ RwReal coef;
    /* 0x10 */ RwReal invBumpWidth; /* 1 / the bumped texture's width */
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
    /* 0x14 */ RwInt32 flag; /* the slot's effect: rpMATFXEFFECT* */
} MatFXEffectData;
CHECK_SIZEOF(MatFXEffectData, 0x18);

#define rpMATFXNUMSLOTS 2

/* The material effects of a material (from a free list) */
typedef struct rpMatFXMaterialData {
    /* 0x00 */ MatFXEffectData data[rpMATFXNUMSLOTS];
    /* 0x30 */ RwInt32 flags; /* the material's effects: rpMATFXEFFECT* */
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
RwTexture *_rpMatFXTextureMaskCreate(RwTexture *baseTexture, RwTexture *bumpTexture);

/* attaches the plugin, with the GameCube multi-texturing; TRUE on success */
RwBool RpMatFXPluginAttach(void);

/* atomics and world sectors */
RpAtomic *RpMatFXAtomicEnableEffects(RpAtomic *atomic); /* enables its material effects */
RwBool RpMatFXAtomicQueryEffects(RpAtomic *atomic);     /* whether an atomic has material effects */
/* enables its material effects */
RpWorldSector *RpMatFXWorldSectorEnableEffects(RpWorldSector *worldSector);

/* materials */
RpMaterial *RpMatFXMaterialSetEffects(RpMaterial *material, RwInt32 flags);
RwInt32 RpMatFXMaterialGetEffects(const RpMaterial *material);
/* the bump map */
RpMaterial *RpMatFXMaterialSetBumpMapTexture(RpMaterial *material, RwTexture *texture);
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
void _rpDlMatFXMeshRender(RpMesh *mesh, RpGameCubeDisplayList *dList, void *object, RwMatrix *ltm,
                          RpGameCubeRenderMesh *pipeData);
/* the vertex format of material effects geometries */
extern RpGameCubeVertexFormat *_rpGCMatFXVtxFmtNBT;
/* builds the binormals and tangents of a skinned geometry's render mesh */
void _rpGameCubeMTPipeDataCalcNBTs(RpGameCubeRenderMesh *pipeData, RpGameCubeVertexFormat *vtxFmt,
                                   RwInt32 numVerts);
/* whether any of a render mesh's materials has a GameCube multi-texture effect that needs
 * binormals and tangents */
RwBool _rpGameCubeMTPipeDataQueryNBTs(RpGameCubeRenderMesh *pipeData);

/* platform pipelines and render setup */
RwBool _rpMatFXPipelinesCreate(void);
RwBool _rpMatFXPipelinesDestroy(void); /* destroys them */
RpAtomic *_rpMatFXPipelineAtomicSetup(RpAtomic *atomic);
RpWorldSector *_rpMatFXPipelineWorldSectorSetup(RpWorldSector *sector);
RwBool _rpMatFXSetupDualRenderState(MatFXDualData *dualData, RwInt32 renderState);
/* the bumped texture made from a bump map texture and the material's texture */
RwTexture *_rpMatFXSetupBumpMapTexture(RwTexture *baseTexture, RwTexture *bumpTexture);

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
RpMTEffect *RpMTEffectCreateDummy(void);    /* creates an effect for no platform */
void RpMTEffectDestroy(RpMTEffect *effect); /* releases a reference, destroying it with the last */
/* finds an effect by name, reading it from the effect path when no dictionary has it; adds a
 * reference */
RpMTEffect *RpMTEffectFind(RwChar *name);
RpMTEffect *RpMTEffectSetName(RpMTEffect *effect, RwChar *name);
RpMTEffect *RpMTEffectAddRef(RpMTEffect *effect); /* adds a reference */

#define rpMULTITEXTUREMAXTEXTURES 8

/* A platform's multi-texture material plugin */
typedef struct rpMultiTexturePlatform {
    /* 0x00 */ RwPlatformID platformID;
    /* 0x04 */ RwUInt32 pluginID; /* 0 while the platform has none */
    /* 0x08 */ RwInt32 offset;    /* of a material's texture set for the platform */
    /* 0x0C */ RwUInt32 dataSize; /* the bytes of platform data after each texture set */
} rpMultiTexturePlatform;
CHECK_SIZEOF(rpMultiTexturePlatform, 0x10);

/* A material's textures for a platform and the effect that renders them; the platform's data
 * follows it */
typedef struct RpMultiTexture {
    /* 0x00 */ rpMultiTexturePlatform *platform;
    /* 0x04 */ RwUInt32 numTextures;
    /* 0x08 */ RwTexture *textures[rpMULTITEXTUREMAXTEXTURES];
    /* 0x28 */ RwUInt8 coords[rpMULTITEXTUREMAXTEXTURES]; /* each texture's coordinate set */
    /* 0x30 */ RpMTEffect *effect;
    /* 0x34 */ void *platformData; /* NULL for none */
} RpMultiTexture;
CHECK_SIZEOF(RpMultiTexture, 0x38);

/* multi-texturing */
RwBool _rpMultiTexturePluginAttach(void);
/* registers a platform's material plugin with platform data of size bytes */
RwBool _rpMaterialRegisterMultiTexturePlugin(RwPlatformID platformID, RwUInt32 pluginID,
                                             RwUInt32 size);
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

/* A texture coordinate generator of a GameCube effect (GXSetTexCoordGen2) (name inferred) */
typedef struct MTEffectGameCubeTexGen {
    /* 0x00 */ RwUInt32 flags; /* rpMTGCNDISABLED, rpMTGCNTEXGEN* */
    /* 0x04 */ GXTexGenType func;
    /* 0x08 */ GXTexGenSrc src; /* texture coordinates follow the material's sets */
    /* 0x0C */ RwUInt32 mtx;
    /* 0x10 */ RwUInt32 postMtx;
    /* 0x14 */ RwUInt16 scaleS;
    /* 0x16 */ RwUInt16 scaleT;
} MTEffectGameCubeTexGen;
CHECK_SIZEOF(MTEffectGameCubeTexGen, 0x18);

/* A TEV stage of a GameCube effect (name inferred) */
typedef struct MTEffectGameCubeTevStage {
    /* 0x00 */ RwUInt32 colorIn[4]; /* GXTevColorArg */
    /* 0x10 */ RwUInt32 alphaIn[4]; /* GXTevAlphaArg */
    /* 0x20 */ RwUInt32 colorOp;
    /* 0x24 */ RwUInt32 colorBias;
    /* 0x28 */ RwUInt32 colorScale;
    /* 0x2C */ RwUInt8 colorClamp;
    /* 0x30 */ RwUInt32 colorOut;
    /* 0x34 */ RwUInt32 alphaOp;
    /* 0x38 */ RwUInt32 alphaBias;
    /* 0x3C */ RwUInt32 alphaScale;
    /* 0x40 */ RwUInt8 alphaClamp;
    /* 0x44 */ RwUInt32 alphaOut;
    /* 0x48 */ RwUInt32 kColorSel;
    /* 0x4C */ RwUInt32 kAlphaSel;
    /* 0x50 */ RwUInt32 texCoord;
    /* 0x54 */ RwUInt32 texMap;
    /* 0x58 */ GXChannelID color;
    /* 0x5C */ RwUInt32 flags;    /* rpMTGCNDISABLED */
    /* 0x60 */ RwUInt32 indirect; /* the packed indirect stage setup, or 0 for a direct stage */
} MTEffectGameCubeTevStage;
CHECK_SIZEOF(MTEffectGameCubeTevStage, 0x64);

/* A texture matrix of a GameCube effect, applied after the matrix of its source (name inferred) */
typedef struct MTEffectGameCubeTexMtx {
    /* 0x00 */ RwUInt32 id;
    /* 0x04 */ RwInt32 source; /* see GetTexFrameMatrix */
    /* 0x08 */ RwUInt32 flags; /* rpMTGCNTEXMTX* */
    /* 0x0C */ Mtx matrix;
} MTEffectGameCubeTexMtx;
CHECK_SIZEOF(MTEffectGameCubeTexMtx, 0x3C);

/* An indirect texture matrix of a GameCube effect, applied after the matrix of its source (name
 * inferred) */
typedef struct MTEffectGameCubeIndMtx {
    /* 0x00 */ RwUInt32 id;
    /* 0x04 */ RwInt32 source;
    /* 0x08 */ RwUInt32 flags;
    /* 0x0C */ RwReal offset[2][3];
    /* 0x24 */ RwInt32 scaleExp;
} MTEffectGameCubeIndMtx;
CHECK_SIZEOF(MTEffectGameCubeIndMtx, 0x28);

/* An indirect texture stage of a GameCube effect (name inferred) */
typedef struct MTEffectGameCubeIndStage {
    /* 0x00 */ RwUInt32 flags; /* rpMTGCNDISABLED */
    /* 0x04 */ RwUInt32 texCoord;
    /* 0x08 */ RwUInt32 texMap;
    /* 0x0C */ RwUInt32 scaleS;
    /* 0x10 */ RwUInt32 scaleT;
} MTEffectGameCubeIndStage;
CHECK_SIZEOF(MTEffectGameCubeIndStage, 0x14);

/* The GameCube data of a multi-texture effect (name inferred): the GX state it renders with. The
 * arrays follow the effect, which a GameCube effect is allocated with. */
typedef struct MTEffectGameCube {
    /* 0x00 */ RwUInt32 flags;     /* rpMTGCNEFFECT* */
    /* 0x04 */ RwUInt8 maxTexGens; /* the arrays' sizes */
    /* 0x05 */ RwUInt8 maxTevStages;
    /* 0x06 */ RwUInt8 maxTexMtx;
    /* 0x07 */ RwUInt8 maxIndStages;
    /* 0x08 */ RwUInt8 maxIndMtx;
    /* 0x09 */ RwUInt8 numTexGens;
    /* 0x0A */ RwUInt8 numTevStages;
    /* 0x0B */ RwUInt8 numTexMtx;
    /* 0x0C */ RwUInt8 numIndStages;
    /* 0x0D */ RwUInt8 numIndMtx;
    /* 0x0E */ GXColorS10 tevColors[4]; /* registers 0 to 2, then the previous register */
    /* 0x2E */ GXColor kColors[4];
    /* 0x40 */ MTEffectGameCubeTexMtx *texMtx;
    /* 0x44 */ MTEffectGameCubeTexGen *texGens;
    /* 0x48 */ MTEffectGameCubeIndMtx *indMtx;
    /* 0x4C */ MTEffectGameCubeIndStage *indStages;
    /* 0x50 */ MTEffectGameCubeTevStage *tevStages;
    /* 0x54 */ RwBlendFunction srcBlend;
    /* 0x58 */ RwBlendFunction dstBlend;
} MTEffectGameCube;
CHECK_SIZEOF(MTEffectGameCube, 0x5C);

/* A GameCube multi-texture effect (name inferred) */
typedef struct RpMTEffectGameCube {
    /* 0x00 */ RpMTEffect effect;
    /* 0x30 */ MTEffectGameCube data;
} RpMTEffectGameCube;
CHECK_SIZEOF(RpMTEffectGameCube, 0x8C);

/* The fields of a TEV stage's packed indirect setup (GXSetTevIndirect) (name inferred) */
typedef struct MTEffectGameCubeIndirect {
    /* 0x00 */ RwUInt32 indStage;
    /* 0x04 */ RwUInt32 format;
    /* 0x08 */ RwUInt32 biasSel;
    /* 0x0C */ RwUInt32 matrixSel;
    /* 0x10 */ RwUInt32 wrapS;
    /* 0x14 */ RwUInt32 wrapT;
    /* 0x18 */ RwUInt8 addPrev;
    /* 0x19 */ RwUInt8 utcLod;
    /* 0x1C */ RwUInt32 alphaSel;
} MTEffectGameCubeIndirect;
CHECK_SIZEOF(MTEffectGameCubeIndirect, 0x20);

/* A GameCube material's platform data: callbacks around rendering it with its effect (name
 * inferred) */
typedef void (*MTGameCubeRenderCallBack)(RpMaterial *material, RpAtomic *atomic,
                                         RpGameCubeRenderMesh *renderMesh, void *data);
typedef struct MTGameCubeMaterialData {
    /* 0x0 */ MTGameCubeRenderCallBack preRender;
    /* 0x4 */ MTGameCubeRenderCallBack postRender;
    /* 0x8 */ void *data;
} MTGameCubeMaterialData;
CHECK_SIZEOF(MTGameCubeMaterialData, 0xC);

/* GameCube multi-texture effects */
RwBool _rpGameCubeMTDataPluginAttach(void); /* registers the GameCube effect callbacks */
/* creates a GameCube effect with room for the stages, generators and matrices */
RpMTEffect *RpGameCubeMTEffectCreate(RwUInt32 numTevStages, RwUInt32 numTexGens, RwUInt32 numTexMtx,
                                     RwUInt32 numIndStages, RwUInt32 numIndMtx);
MTEffectGameCube *RpGameCubeMTEffectGetConfig(RpMTEffect *effect); /* its GameCube data */
/* unpacks a TEV stage's indirect setup */
void RpGameCubeTevIndUnpack(MTEffectGameCubeIndirect *indirect, const RwUInt32 *packed);
RwBool _rpGameCubeMTPipePluginAttach(void); /* registers the GameCube engine plugin */

/* renders a mesh with its material's GameCube multi-texture effect */
void _rpGameCubeMTMeshRenderCallBack(RpGameCubeDisplayList *displayList, RpMaterial *material,
                                     RpAtomic *atomic, RpGameCubeRenderMesh *renderMesh,
                                     RwMatrix *ltm);
RwBool _rpMultiTexturePlatformPluginsAttach(void); /* attaches the GameCube multi-texturing */

#ifdef __cplusplus
}
#endif

#endif
