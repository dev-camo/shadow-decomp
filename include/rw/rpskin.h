#ifndef RW_RPSKIN_H
#define RW_RPSKIN_H

#include "rw/rphanim.h"
#include "rw/rpworld.h"
#include "layout_check.h"

/* RenderWare skinning (plugin ID 0x116): the bone weights and indices of a geometry's vertices, the
 * matrices that take the skin to each bone, and the split of the skin's meshes into bone-limited
 * batches. The type and field names are inferred from the stream format and the code that uses
 * them. */

#ifdef __cplusplus
extern "C" {
#endif

#define rpID_SKINPLUGIN 0x116

/* the memory hints of the skin plugin's allocations; the second is for memory freed before the
 * allocating function returns */
#define rwMEMHINT_SKIN (rwMEMHINTDUR_EVENT | rpID_SKINPLUGIN)
#define rwMEMHINT_SKINTEMP (rwMEMHINTDUR_FUNCTION | rpID_SKINPLUGIN)

/* skin pipeline types (inferred) */
#define SKINPIPELINEAUTO 0 /* chosen by whether the atomic has material effects */
#define SKINPIPELINEGENERIC 1
#define SKINPIPELINEMATFX 2
#define SKINPIPELINETOON 3

/* the pipelines fn_80451D60 opens (inferred); the toon bit is passed but opens nothing */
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

/* A skin (0x4C bytes) */
typedef struct RpSkin {
    /* 0x00 */ RwUInt32 numBones;
    /* 0x04 */ RwUInt32 numBoneIds; /* the bones that some vertex uses */
    /* 0x08 */ RwUInt8 *boneIds;
    /* 16-byte aligned when the core allocates the skin; 4-byte aligned in the native stream
     * reader's single block */
    /* 0x0C */ RwMatrix *skinToBoneMatrices;
    /* 0x10 */ RwUInt32 maxNumWeightsForVertex;
    /* 0x14 */ RwUInt32 *vertexBoneIndices; /* four byte-sized bone indices per vertex */
    /* 0x18 */ RwMatrixWeights *vertexBoneWeights;
    /* 0x1C */ void *positions;       /* GameCube: the instanced bind-pose positions (inferred) */
    /* 0x20 */ void *normals;         /* and normals (inferred) */
    /* 0x24 */ RwUInt8 *weights;      /* GameCube: the vertex weights as bytes, heaviest first */
    /* 0x28 */ RwUInt8 *indices;      /* GameCube: the bone indices in the same order */
    /* 0x2C */ RwUInt32 pipelineType; /* which skin pipeline renders it (inferred) */
    /* 0x30 */ SkinSplitData skinSplitData;
    /* 0x48 */ void *unaligned; /* the allocation of the bone ids, matrices, indices and weights */
} RpSkin;
CHECK_SIZEOF(RpSkin, 0x4C);

/* The skin data of an atomic (0xC bytes) */
typedef struct SkinAtomicData {
    /* 0x0 */ RpHAnimHierarchy *hierarchy;
    /* 0x4 */ void *positions; /* GameCube: the instanced bind-pose positions (inferred) */
    /* 0x8 */ void *normals;
} SkinAtomicData;
CHECK_SIZEOF(SkinAtomicData, 0xC);

/* The plugin's globals (0x40 bytes) */
typedef struct SkinGlobals {
    /* 0x00 */ RwInt32 engineOffset;
    /* 0x04 */ RwInt32 atomicOffset;
    /* 0x08 */ RwInt32 geometryOffset;
    /* 0x0C */ RwMatrix *matrixCache; /* 16-byte aligned, inside matrixCacheUnaligned */
    /* 0x10 */ void *matrixCacheUnaligned;
    /* 0x14 */ RwUInt32 field_0x14;
    /* 0x18 */ RwFreeList *freeList; /* RpSkin entries */
    /* 0x1C */ RwUInt32 field_0x1C;
    /* 0x20 */ RwInt32 numInstances;     /* engine plugin constructions */
    /* 0x24 */ RxPipeline *pipelines[3]; /* by skin pipeline type (inferred) */
    /* 0x30 */ RwUInt8 field_0x30[0x10];
} SkinGlobals;
CHECK_SIZEOF(SkinGlobals, 0x40);

extern SkinGlobals lbl_8056D708;

/* The streams and sizes the vertex skinning kernels work on */
typedef struct SkinKernelParams {
    /* 0x00 */ void *dstPositions;
    /* 0x04 */ void *dstNormals;
    /* 0x08 */ void *srcPositions;
    /* 0x0C */ void *srcNormals;
    /* 0x10 */ RwInt32 positionSize; /* bytes per component */
    /* 0x14 */ RwInt32 normalSize;
    /* 0x18 */ RwInt32 nbtSize; /* bytes of a vertex's binormal and tangent, or 0 */
    /* 0x1C */ RwInt32 numVertices;
} SkinKernelParams;
CHECK_SIZEOF(SkinKernelParams, 0x20);

/* The header of an instanced vertex buffer: the GX draw sync token of its last use, then the
 * buffer's resource entry just before the 32-byte aligned vertices (inferred) */
typedef struct SkinVertexBuffer {
    /* 0x0 */ RwUInt16 syncToken;
} SkinVertexBuffer;
CHECK_SIZEOF(SkinVertexBuffer, 0x2);

#define SKINVERTEXBUFFERENTRY(vertices) (((RwResEntry **)(vertices))[-1])
#define SKINVERTEXBUFFER(vertices) ((SkinVertexBuffer *)(SKINVERTEXBUFFERENTRY(vertices) + 1))

#define RPSKINATOMICGETDATA(atomic)                                                                \
    RWPLUGINOFFSET(SkinAtomicData, atomic, lbl_8056D708.atomicOffset)
#define RPSKINGEOMETRYGETDATA(geometry)                                                            \
    (*RWPLUGINOFFSET(RpSkin *, geometry, lbl_8056D708.geometryOffset))

/* skins */
RwBool fn_8044BAB4(RpSkin *skin); /* destroys the split data */
RwStream *fn_8044BB18(RwStream *stream, const RpSkin *skin);
RwStream *fn_8044BBFC(RwStream *stream, RpSkin *skin);
RwInt32 fn_8044BDBC(const RpSkin *skin);
RpSkin *fn_8044BDF0(RwUInt32 numVertices, RwUInt32 numBones, RwUInt32 numBonesUsed,
                    RwUInt32 maxWeights, RwMatrixWeights *vertexWeights, RwUInt32 *vertexIndices,
                    RwMatrix *inverseMatrices);
RwBool fn_8044CB90(void); /* attaches the plugin */
RpAtomic *fn_8044CC98(RpAtomic *atomic, RpHAnimHierarchy *hierarchy);
RpSkin *fn_8044CCAC(RpGeometry *geometry);
RpGeometry *fn_8044CCC0(RpGeometry *geometry, RpSkin *skin);
RpSkin *fn_8044CD4C(RpSkin *skin);
RwUInt32 *fn_8044CDBC(RpSkin *skin);

/* GameCube (inferred from their use) */
/* sorts the weights heaviest first and makes the byte weights and indices for the kernels */
RpSkin *fn_8044E408(RpSkin *skin, RwUInt32 numVertices);
void *fn_8044D924(void *object, RpGameCubeRenderMesh *pipeData); /* instance */
void *fn_8044DA3C(void *object, RpGameCubeRenderMesh *pipeData); /* reinstance */
void *fn_8044DE74(void *object, RpGameCubeRenderMesh *pipeData); /* render */
/* loads a bone matrix into the GX position (and normal) matrix at index */
void fn_8044DC4C(RwMatrix *matrix, RwUInt32 index, RwBool normals);
/* loads the bone matrices of a split mesh */
void fn_8044DD1C(RpSkin *skin, RwUInt32 mesh, RwBool normals);
RpGeometry *fn_8044E6BC(RpGeometry *geometry);   /* instances a skinned geometry */
RpGeometry *fn_8044E758(RpGeometry *geometry);   /* releases a skin's instance data */
RwInt32 fn_8044E7D0(const RpGeometry *geometry); /* native stream size */
RwStream *fn_8044E89C(RwStream *stream, const RpGeometry *geometry); /* native stream write */
RwStream *fn_8044EAD0(RwStream *stream, RpGeometry *geometry);       /* native stream read */
RwInt32 fn_8044EE3C(const RpAtomic *atomic);                         /* atomic stream size */
/* the instancing of the skin's geometry (inferred) */
RwResEntry *fn_8044F9E4(RpGeometry *geometry, void *owner, RwResEntry **resEntryOwner);
RwResEntry *fn_80450938(RpGeometry *geometry, void *owner, RwResEntry **resEntryOwner);
/* the callbacks of the material effects pipeline: instance, reinstance and render */
RpAtomic *fn_80451A6C(RpAtomic *atomic, RpGameCubeRenderMesh *renderMesh);
RpAtomic *fn_80451B20(RpAtomic *atomic, RpGameCubeRenderMesh *renderMesh);
RpAtomic *fn_80451BCC(RpAtomic *atomic, RpGameCubeRenderMesh *renderMesh);
RwBool fn_80451D60(RwUInt32 flags);                    /* opens the pipelines */
RwBool fn_80451E0C(void);                              /* closes the pipelines */
RpAtomic *fn_80451E6C(RpAtomic *atomic, RwInt32 type); /* sets the skin pipeline */

/* the skinning kernels (GameCube, hand-written assembly): the bone matrices, then the vertices with
 * up to two, three or four weights, positions alone or with normals */
void fn_80450D6C(RwMatrix *matrices, RwMatrix *skinToBone, RwMatrix *boneMatrices, RwMatrix *toSkin,
                 RwUInt8 *boneIds, RwUInt32 numBoneIds);
void fn_80450F68(RwMatrix *matrices, RpSkin *skin, SkinKernelParams *params);
void fn_80451080(RwMatrix *matrices, RpSkin *skin, SkinKernelParams *params);
void fn_80451254(RwMatrix *matrices, RpSkin *skin, SkinKernelParams *params);
void fn_804513C4(RwMatrix *matrices, RpSkin *skin, SkinKernelParams *params);
void fn_80451618(RwMatrix *matrices, RpSkin *skin, SkinKernelParams *params);
void fn_804517C8(RwMatrix *matrices, RpSkin *skin, SkinKernelParams *params);

#ifdef __cplusplus
}
#endif

#endif
