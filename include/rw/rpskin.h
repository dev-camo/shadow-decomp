#ifndef RW_RPSKIN_H
#define RW_RPSKIN_H

#include "rw/rphanim.h"
#include "rw/rpworld.h"
#include "layout_check.h"

/* RenderWare skinning (plugin ID 0x116): the bone weights and indices of a geometry's vertices, the
 * matrices that take the skin to each bone, and the split of the skin's meshes into bone-limited
 * batches. rwcore.h says where the names come from. */

#ifdef __cplusplus
extern "C" {
#endif

#define rpID_SKINPLUGIN 0x116

/* the memory hints of the skin plugin's allocations; the second is for memory freed before the
 * allocating function returns */
#define rwMEMHINT_SKIN (rwMEMHINTDUR_EVENT | rpID_SKINPLUGIN)
#define rwMEMHINT_SKINTEMP (rwMEMHINTDUR_FUNCTION | rpID_SKINPLUGIN)

/* The skin pipelines */
typedef enum RpSkinType {
    rpNASKINTYPE = 0, /* chosen by whether the atomic has material effects */
    rpSKINTYPEGENERIC = 1,
    rpSKINTYPEMATFX = 2,
    rpSKINTYPETOON = 3,
    rpSKINTYPEFORCEENUMSIZEINT = 0x7FFFFFFF
} RpSkinType;

/* the pipelines _rpSkinPipelinesCreate opens (inferred); the toon bit is passed but opens
 * nothing */
#define SKINPIPELINEOPENGENERIC 0x1
#define SKINPIPELINEOPENMATFX 0x2
#define SKINPIPELINEOPENTOON 0x4

/* The weights of up to four bones on a vertex */
typedef struct RwMatrixWeights {
    /* 0x0 */ RwReal w0;
    /* 0x4 */ RwReal w1;
    /* 0x8 */ RwReal w2;
    /* 0xC */ RwReal w3;
} RwMatrixWeights;
CHECK_SIZEOF(RwMatrixWeights, 0x10);

/* How the skin's meshes are split so that each batch uses at most boneLimit bones: the bone
 * remap table, then a byte pair per mesh, then a byte pair per run of bones (meanings inferred) */
typedef struct SkinSplitData {
    /* 0x00 */ RwUInt32 boneLimit;
    /* 0x04 */ RwUInt32 numMeshes;
    /* 0x08 */ RwUInt32 numRLE;
    /* 0x0C */ RwUInt8 *matrixRemapIndices; /* numBones entries; the block's allocation */
    /* 0x10 */ RwUInt8 *meshRLECount;       /* first run and number of runs of each mesh */
    /* 0x14 */ RwUInt8 *meshRLE;            /* first bone and number of bones of each run */
} SkinSplitData;
CHECK_SIZEOF(SkinSplitData, 0x18);

/* The bones of a skin */
typedef struct SkinBoneData {
    /* 0x0 */ RwUInt32 numBones;
    /* 0x4 */ RwUInt32 numUsedBones; /* the bones that some vertex uses */
    /* 0x8 */ RwUInt8 *usedBoneList;
    /* From the bind pose to each bone. 16-byte aligned when the core allocates the skin; 4-byte
     * aligned in the native stream reader's single block */
    /* 0xC */ RwMatrix *invBoneToSkinMat;
} SkinBoneData;
CHECK_SIZEOF(SkinBoneData, 0x10);

/* The bones that move each vertex */
typedef struct SkinVertexMaps {
    /* 0x0 */ RwUInt32 maxWeights;     /* the most bones on one vertex */
    /* 0x4 */ RwUInt32 *matrixIndices; /* four byte-sized bone indices per vertex */
    /* 0x8 */ RwMatrixWeights *matrixWeights;
} SkinVertexMaps;
CHECK_SIZEOF(SkinVertexMaps, 0xC);

/* GameCube: the instanced vertices of a skin's bind pose, and the weights and bone indices of each
 * vertex as bytes, heaviest first */
typedef struct SkinPlatformData {
    /* 0x00 */ void *vertices;
    /* 0x04 */ void *normals;
    /* 0x08 */ RwUInt8 *weights;
    /* 0x0C */ RwUInt8 *indices;
    /* 0x10 */ RwUInt32 skinType; /* an RpSkinType: the pipeline that renders it */
} SkinPlatformData;
CHECK_SIZEOF(SkinPlatformData, 0x14);

/* A skin */
typedef struct RpSkin {
    /* 0x00 */ SkinBoneData boneData;
    /* 0x10 */ SkinVertexMaps vertexMaps;
    /* 0x1C */ SkinPlatformData platformData;
    /* 0x30 */ SkinSplitData skinSplitData;
    /* 0x48 */ void *unaligned; /* the allocation of the bone list, matrices, indices and weights */
} RpSkin;
CHECK_SIZEOF(RpSkin, 0x4C);

/* GameCube: the instanced vertices of the bind pose, for an atomic that has its own */
typedef struct SkinAtomicPlatformData {
    /* 0x0 */ void *vertices;
    /* 0x4 */ void *normals;
} SkinAtomicPlatformData;
CHECK_SIZEOF(SkinAtomicPlatformData, 0x8);

/* The skin data of an atomic */
typedef struct SkinAtomicData {
    /* 0x0 */ RpHAnimHierarchy *hierarchy;
    /* 0x4 */ SkinAtomicPlatformData platformData;
} SkinAtomicData;
CHECK_SIZEOF(SkinAtomicData, 0xC);

/* The matrices of the bones while a skin is rendered */
typedef struct SkinMatrixCache {
    /* 0x0 */ RwMatrix *aligned; /* 16-byte aligned, inside the allocation */
    /* 0x4 */ void *unaligned;   /* the allocation */
} SkinMatrixCache;
CHECK_SIZEOF(SkinMatrixCache, 0x8);

/* GameCube: the skin pipelines, by RpSkinType */
typedef struct SkinGlobalPlatform {
    /* 0x0 */ RxPipeline *pipelines[5];
} SkinGlobalPlatform;
CHECK_SIZEOF(SkinGlobalPlatform, 0x14);

/* The plugin's globals */
typedef struct SkinGlobals {
    /* 0x00 */ RwInt32 engineOffset;
    /* 0x04 */ RwInt32 atomicOffset;
    /* 0x08 */ RwInt32 geometryOffset;
    /* 0x0C */ SkinMatrixCache matrixCache;
    /* 0x14 */ RwUInt32 numMatrices;
    /* 0x18 */ RwFreeList *freeList; /* RpSkin entries */
    /* 0x1C */ RwModuleInfo module;
    /* 0x24 */ SkinGlobalPlatform platform;
    /* 0x38 */ SkinSplitData *skinSplitData; /* no function of the game uses it */
} SkinGlobals;
CHECK_SIZEOF(SkinGlobals, 0x3C);

extern SkinGlobals _rpSkinGlobals;

/* The streams and sizes the vertex skinning kernels work on */
typedef struct SkinAsmData {
    /* 0x00 */ void *dstVertices;
    /* 0x04 */ void *dstNormals;
    /* 0x08 */ void *srcVertices;
    /* 0x0C */ void *srcNormals;
    /* 0x10 */ RwInt32 posSize; /* bytes per component */
    /* 0x14 */ RwInt32 nrmSize;
    /* 0x18 */ RwInt32 nrmSkip; /* bytes of a vertex's binormal and tangent, or 0 */
    /* 0x1C */ RwInt32 numVerts;
} SkinAsmData;
CHECK_SIZEOF(SkinAsmData, 0x20);

/* The header of an instanced vertex buffer: the GX draw sync token of its last use, then the
 * buffer's resource entry just before the 32-byte aligned vertices (inferred) */
typedef struct SkinVertexBuffer {
    /* 0x0 */ RwUInt16 syncToken;
} SkinVertexBuffer;
CHECK_SIZEOF(SkinVertexBuffer, 0x2);

#define SKINVERTEXBUFFERENTRY(vertices) (((RwResEntry **)(vertices))[-1])
#define SKINVERTEXBUFFER(vertices) ((SkinVertexBuffer *)(SKINVERTEXBUFFERENTRY(vertices) + 1))

#define RPSKINATOMICGETDATA(atomic)                                                                \
    RWPLUGINOFFSET(SkinAtomicData, atomic, _rpSkinGlobals.atomicOffset)
#define RPSKINGEOMETRYGETDATA(geometry)                                                            \
    (*RWPLUGINOFFSET(RpSkin *, geometry, _rpSkinGlobals.geometryOffset))

/* skins */
RpSkin *_rpSkinSplitDataCreate(RpSkin *skin, RwUInt32 boneLimit, RwUInt32 numMatrices,
                               RwUInt32 numMeshes, RwUInt32 numRLE);
RwBool _rpSkinSplitDataDestroy(RpSkin *skin);
RwStream *_rpSkinSplitDataStreamWrite(RwStream *stream, const RpSkin *skin);
RwStream *_rpSkinSplitDataStreamRead(RwStream *stream, RpSkin *skin);
RwInt32 _rpSkinSplitDataStreamGetSize(const RpSkin *skin);
RwBool RpSkinPluginAttach(void);
RpAtomic *RpSkinAtomicSetHAnimHierarchy(RpAtomic *atomic, RpHAnimHierarchy *hierarchy);
RpSkin *RpSkinGeometryGetSkin(RpGeometry *geometry);
RpGeometry *RpSkinGeometrySetSkin(RpGeometry *geometry, RpSkin *skin);
RpSkin *RpSkinDestroy(RpSkin *skin);
RwUInt32 *RpSkinGetVertexBoneIndices(RpSkin *skin);

/* GameCube */
void *_rpSkinInstanceCallback(void *object, RxGameCubePipeData *pipeData);
void *_rpSkinAtomicReinstanceCallBack(void *object, RxGameCubePipeData *pipeData);
void *_rpSkinRenderCallback(void *object, RxGameCubePipeData *pipeData);
/* loads a bone matrix into the GX position (and normal) matrix at index */
void _rpSkinLoadMatrix(RwMatrix *matrix, RwUInt32 index, RwBool normals);
/* loads the bone matrices of a split mesh */
void _rpSkinLoadMatrixPalette(RpSkin *skin, RwUInt32 mesh, RwBool normals);
RpGeometry *_rpSkinInitialize(RpGeometry *geometry);           /* instances a skinned geometry */
RpGeometry *_rpSkinDeinitialize(RpGeometry *geometry);         /* releases a skin's instance data */
RwInt32 _rpSkinGeometryNativeSize(const RpGeometry *geometry); /* native stream size */
/* native stream write */
RwStream *_rpSkinGeometryNativeWrite(RwStream *stream, const RpGeometry *geometry);
/* native stream read */
RwStream *_rpSkinGeometryNativeRead(RwStream *stream, RpGeometry *geometry);
RwInt32 _rpSkinAtomicNativeSize(const RpAtomic *atomic); /* atomic stream size */
/* the instancing of the skin's geometry */
RwResEntry *_rwDlGeometrySkinInstanceOptimized(RpGeometry *geometry, void *owner,
                                               RwResEntry **resEntryOwner);
RwResEntry *_rwDlGeometrySkinInstanceFast(RpGeometry *geometry, void *owner,
                                          RwResEntry **resEntryOwner);
/* the callbacks of the material effects pipeline: instance, reinstance and render */
RpAtomic *_rpSkinMatFXAtomicInstanceCallBack(RpAtomic *object, RxGameCubePipeData *pipeData);
RpAtomic *_rpSkinMatFXAtomicReinstanceCallBack(RpAtomic *object, RxGameCubePipeData *pipeData);
RpAtomic *_rpSkinMatFXRenderCallback(RpAtomic *object, RxGameCubePipeData *pipeData);
RwBool _rpSkinPipelinesCreate(RwUInt32 type);                        /* opens the pipelines */
RwBool _rpSkinPipelinesDestroy(void);                                /* closes the pipelines */
RpAtomic *_rpSkinPipelinesAttach(RpAtomic *atomic, RpSkinType type); /* sets the skin pipeline */

/* the skinning kernels (GameCube, hand-written assembly): the bone matrices, then the vertices with
 * up to two, three or four weights, positions alone or with normals */
void _rpSkinMatrixBlendUpdateASM(RwMatrix *matrices, RwMatrix *skinToBone, RwMatrix *boneMatrices,
                                 RwMatrix *toSkin, RwUInt8 *boneIds, RwUInt32 numBoneIds);
void _rwDlSkinUpdate2WeightsP(RwMatrix *matrices, RpSkin *skin, SkinAsmData *params);
void _rwDlSkinUpdate2WeightsPN(RwMatrix *matrices, RpSkin *skin, SkinAsmData *params);
void _rwDlSkinUpdate3WeightsP(RwMatrix *matrices, RpSkin *skin, SkinAsmData *params);
void _rwDlSkinUpdate3WeightsPN(RwMatrix *matrices, RpSkin *skin, SkinAsmData *params);
void _rwDlSkinUpdate4WeightsP(RwMatrix *matrices, RpSkin *skin, SkinAsmData *params);
void _rwDlSkinUpdate4WeightsPN(RwMatrix *matrices, RpSkin *skin, SkinAsmData *params);

#ifdef __cplusplus
}
#endif

#endif
