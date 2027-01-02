#ifndef RW_RPPTANK_H
#define RW_RPPTANK_H

#include "rw/rpworld.h"
#include "layout_check.h"

/* RenderWare particle tank (plugin ID 0x12F): an atomic that draws up to a maximum number of
 * particles from per-particle data streams or per-tank constants. The data flag values follow the
 * sizes of the streams they select (datasize); the names of the flags are inferred from the code
 * that uses them. */

#ifdef __cplusplus
extern "C" {
#endif

#define rpID_PTANKPLUGIN 0x12F

/* data flags: the per-particle streams */
#define rpPTANKDFLAGPOSITION 0x1        /* RwV3d */
#define rpPTANKDFLAGCOLOR 0x2           /* RwRGBA */
#define rpPTANKDFLAGSIZE 0x4            /* RwV2d */
#define rpPTANKDFLAGMATRIX 0x8          /* RwMatrix */
#define rpPTANKDFLAGNORMAL 0x10         /* RwV3d */
#define rpPTANKDFLAG2DROTATE 0x20       /* RwReal */
#define rpPTANKDFLAGVTXCOLOR 0x40       /* an RwRGBA per corner */
#define rpPTANKDFLAGVTX2TEXCOORDS 0x80  /* two RwTexCoords */
#define rpPTANKDFLAGVTX4TEXCOORDS 0x100 /* an RwTexCoords per corner */
/* All the stream flags, which the create callbacks clear before setting the format */
#define rpPTANKDFLAGSTREAMS                                                                        \
    (rpPTANKDFLAGPOSITION | rpPTANKDFLAGCOLOR | rpPTANKDFLAGSIZE | rpPTANKDFLAGMATRIX |            \
     rpPTANKDFLAGNORMAL | rpPTANKDFLAG2DROTATE | rpPTANKDFLAGVTXCOLOR |                            \
     rpPTANKDFLAGVTX2TEXCOORDS | rpPTANKDFLAGVTX4TEXCOORDS)
/* data flags: the constants used in place of a stream */
#define rpPTANKDFLAGCNSMATRIX 0x8000
#define rpPTANKDFLAGCNS2DROTATE 0x20000
#define rpPTANKDFLAGCNSVTXCOLOR 0x40000
#define rpPTANKDFLAGCNSVTX2TEXCOORDS 0x80000
#define rpPTANKDFLAGCNSVTX4TEXCOORDS 0x100000
/* data flags: the layout */
#define rpPTANKDFLAGUSECENTER 0x1000000  /* particles are placed by their center */
#define rpPTANKDFLAGARRAY 0x10000000     /* one array per stream */
#define rpPTANKDFLAGSTRUCTURE 0x20000000 /* the streams interleaved per particle */

/* What a particle tank is locked for */
typedef enum RpPTankLockFlags {
    rpPTANKLOCKWRITE = 0x40000000,
    rpPTANKLOCKREAD = 0x80000000
} RpPTankLockFlags;

/* Instance-callback dirty flags; names are inferred from the accompanying state writes. */
#define rpPTANKIFLAGACTPCOUNT 0x800000
#define rpPTANKIFLAGBLENDSTATE 0x10000000

/* A locked stream: its first element and the distance between elements */
typedef struct RpPTankLockStruct {
    /* 0x0 */ RwUInt8 *data;
    /* 0x4 */ RwInt32 stride;
} RpPTankLockStruct;
CHECK_SIZEOF(RpPTankLockStruct, 0x8);

/* The streams of a tank by their place in RpPTankData.clusters and in datasize. The names are
 * inferred: each stream is called like its data flag (rpPTANKDFLAGPOSITION and so on). */
#define PTANKCLUSTERPOSITION 0
#define PTANKCLUSTERMATRIX 1
#define PTANKCLUSTERNORMAL 2
#define PTANKCLUSTERSIZE 3
#define PTANKCLUSTERCOLOR 4
#define PTANKCLUSTERVTXCOLOR 5
#define PTANKCLUSTER2DROTATE 6
#define PTANKCLUSTERVTX2TEXCOORDS 7
#define PTANKCLUSTERVTX4TEXCOORDS 8
#define PTANKNUMCLUSTERS 9

/* How a tank's streams are laid out */
typedef struct RpPTankFormatDescriptor {
    /* 0x0 */ RwInt32 numClusters;
    /* 0x4 */ RwInt32 stride; /* of the interleaved particle structure */
    /* 0x8 */ RwInt32 dataFlags;
} RpPTankFormatDescriptor;
CHECK_SIZEOF(RpPTankFormatDescriptor, 0xC);

/* What the callbacks of a tank work on: its streams, the blending and the constants that all
 * particles share where there is no stream */
typedef struct RpPTankData {
    /* 0x00 */ void *data;
    /* 0x04 */ RpPTankLockStruct clusters[PTANKNUMCLUSTERS];
    /* 0x4C */ void *userData; /* GameCube: PTankRenderData while the tank is rendered */
    /* 0x50 */ RpPTankFormatDescriptor format;
    /* 0x5C */ RwUInt32 srcBlend;
    /* 0x60 */ RwUInt32 dstBlend;
    /* 0x64 */ RwBool vertexAlphaBlend;
    /* 0x68 */ RwV2d cCenter;
    /* 0x70 */ RwV2d cSize;
    /* 0x78 */ RwReal cRotate;
    /* 0x7C */ RwRGBA cColor;
    /* 0x80 */ RwRGBA cVtxColor[4];
    /* 0x90 */ RwTexCoords cUV[4];
    /* 0xB0 */ RwMatrix cMatrix;
} RpPTankData;
CHECK_SIZEOF(RpPTankData, 0xF0);

/* The callbacks that allocate, create, instance and render a tank */
typedef void *(*RpPTankAllocCallBack)(RpPTankData *ptankGlobal, RwInt32 maxPCount,
                                      RwUInt32 dataFlags, RwUInt32 platFlags);
typedef RwBool (*RpPTankCreateCallBack)(RpAtomic *atomic, RpPTankData *ptankGlobal,
                                        RwInt32 maxPCount, RwUInt32 dataFlags, RwUInt32 platFlags);
typedef RwBool (*RpPTankInstanceCallBack)(RpAtomic *atomic, RpPTankData *ptankGlobal,
                                          RwInt32 actPCount, RwUInt32 instFlags);
typedef RwBool (*RpPTankRenderCallBack)(RpAtomic *atomic, RpPTankData *ptankGlobal,
                                        RwInt32 actPCount);

typedef struct RpPTankCallBacks {
    /* 0x0 */ RpPTankAllocCallBack alloc;
    /* 0x4 */ RpPTankCreateCallBack create;
    /* 0x8 */ RpPTankInstanceCallBack instance;
    /* 0xC */ RpPTankRenderCallBack render;
} RpPTankCallBacks;
CHECK_SIZEOF(RpPTankCallBacks, 0x10);

/* A GameCube particle kernel: writes the vertices of actPCount particles (hand-written assembly) */
typedef void (*PTankKernel)(RwInt32 actPCount, RwUInt32 flags, RpPTankData *pTankData);

/* What the setup callback of a tank fills in for the callbacks that write the vertices of its
 * particles: the attributes to write, where they go and the axes that the particles face. The
 * GameCube has no such callbacks; one of its kernels writes everything. */
typedef struct RpPTANKInstanceSetupData {
    /* 0x00 */ RwBool instancePositions;
    /* 0x04 */ RwBool instanceUVs;
    /* 0x08 */ RwBool instanceColors;
    /* 0x0C */ RwBool instanceNormals;
    /* 0x10 */ RpPTankLockStruct positionOut;
    /* 0x18 */ RpPTankLockStruct UVOut;
    /* 0x20 */ RpPTankLockStruct colorsOut;
    /* 0x28 */ RpPTankLockStruct normalsOut;
    /* 0x30 */ RwV3d right;
    /* 0x3C */ RwV3d up;
} RpPTANKInstanceSetupData;
CHECK_SIZEOF(RpPTANKInstanceSetupData, 0x48);

/* The callbacks that instance a tank. The names of the types are inferred from the members of
 * RpPTankAtomicExtPrv that hold them (insSetupCB, insPosCB and so on). */
typedef void (*PTankInsSetupCallBack)(RpPTANKInstanceSetupData *setup, RpAtomic *atomic,
                                      RpPTankData *ptankGlobal, RwInt32 actPCount,
                                      RwUInt32 instFlags);
typedef void (*PTankInsPosCallBack)(RpPTankLockStruct *dst, RwV3d *right, RwV3d *up,
                                    RwInt32 actPCount, RpPTankData *ptankGlobal);
typedef void (*PTankInsCallBack)(RpPTankLockStruct *dst, RwInt32 actPCount,
                                 RpPTankData *ptankGlobal);

/* The tank of an atomic */
typedef struct RpPTankAtomicExtPrv {
    /* 0x00 */ RwInt32 maxPCount;
    /* 0x04 */ RwInt32 actPCount;
    /* 0x08 */ RwBool isAStructure;
    /* 0x0C */ void *rawdata;
    /* 0x10 */ RpAtomicCallBackRender defaultRenderCB;
    /* 0x14 */ RpPTankCallBacks ptankCallBacks;
    /* 0x24 */ PTankInsSetupCallBack insSetupCB;
    /* 0x28 */ PTankInsPosCallBack insPosCB; /* GameCube: the particle kernel (PTankKernel) */
    /* 0x2C */ PTankInsCallBack insUVCB;
    /* 0x30 */ PTankInsCallBack insColorsCB;
    /* 0x34 */ PTankInsCallBack insNormalsCB;
    /* 0x38 */ PTankInsSetupCallBack insEndingCB;
    /* 0x3C */ RwUInt32 lockFlags; /* the streams locked for writing since the last unlock */
    /* 0x40 */ RwUInt32 instFlags; /* the streams to instance before the next render */
    /* 0x44 */ RwUInt32 platFlags;
    /* 0x48 */ RpPTankData publicData;
} RpPTankAtomicExtPrv;
CHECK_SIZEOF_GC(RpPTankAtomicExtPrv, 0x138);
CHECK_SIZEOF_PS2(RpPTankAtomicExtPrv, 0x140);

extern RwInt32 _rpPTankAtomicDataOffset; /* atomic plugin offset of the tank */
extern RxPipeline *_rxPTankGameCubeRenderPipeline;

#define PTANKEXT(atomic) (*RWPLUGINOFFSET(RpPTankAtomicExtPrv *, atomic, _rpPTankAtomicDataOffset))

/* The setters of a tank. Their names and parameters are those of the functions in the debug build
 * that rwcore.h names; here their code stands in the callers, so they are macros (inferred). */
#define RpPTankAtomicSetActiveParticlesCount(atomic, count)                                        \
    do {                                                                                           \
        PTANKEXT(atomic)->instFlags |= rpPTANKIFLAGACTPCOUNT;                                      \
        PTANKEXT(atomic)->actPCount = (count);                                                     \
    } while (0)
#define RpPTankAtomicSetTexture(atomic, texture)                                                   \
    do {                                                                                           \
        RpMaterialSetTexture((atomic)->geometry->matList.materials[0], (texture));                 \
    } while (0)
#define RpPTankAtomicSetBlendModes(atomic, srcBlendMode, dstBlendMode)                             \
    do {                                                                                           \
        PTANKEXT(atomic)->publicData.srcBlend = (srcBlendMode);                                    \
        PTANKEXT(atomic)->publicData.dstBlend = (dstBlendMode);                                    \
        PTANKEXT(atomic)->instFlags |= rpPTANKIFLAGBLENDSTATE;                                     \
    } while (0)
#define RpPTankAtomicSetVertexAlpha(atomic, vtxAlphaState)                                         \
    do {                                                                                           \
        PTANKEXT(atomic)->publicData.vertexAlphaBlend = (vtxAlphaState);                           \
    } while (0)

/* the plugin and tank atomics */
RwBool RpPTankPluginAttach(void);
RpAtomic *RpPTankAtomicCreate(RwInt32 maxParticleNum, RwUInt32 dataFlags, RwUInt32 platFlags);
RpAtomic *_rpPTankAtomicCreateCustom(RwInt32 maxParticleNum, RwUInt32 dataFlags, RwUInt32 platFlags,
                                     RpPTankCallBacks *callbacks);
void RpPTankAtomicDestroy(RpAtomic *ptank);
RwBool RpPTankAtomicLock(RpAtomic *atomic, RpPTankLockStruct *dst, RwUInt32 dataFlags,
                         RpPTankLockFlags lockFlag);
RpAtomic *RpPTankAtomicUnlock(RpAtomic *atomic);
#ifdef PLATFORM_PS2
/* Advances a double-buffered PlayStation 2 PTank atomic to its next frame buffer and returns
 * whether that buffer is free (SLUS_212.61 0x2706E8; name verified against an unstripped PS2
 * binary of Sonic Heroes at 0x19C820). */
RwBool RpPTankAtomicSkySwapFrames(RpAtomic *atomic);
/* Inferred name. Returns whether the active PlayStation 2 PTank frame buffer is no longer in
 * flight (SLUS_212.61 0x2707B8). */
RwBool RpPTankAtomicSkyIsFrameAvailable(RpAtomic *atomic);
/* Sets a PlayStation 2 PTank Sky render state (SLUS_212.61 0x2707F0, states 1..2; name verified
 * against an unstripped PS2 binary of Sonic Heroes at 0x197030). State 1 stores the GS ALPHA_2
 * value in the tank's platform data (offset 0xB8, sent with register 0x43 when building packets,
 * e.g. SLUS_212.61 0x270E5C) and clears rpPTANKIFLAGBLENDSTATE in instFlags so rendering does not
 * recompute it from the two blend modes. */
RwBool RpPTankAtomicSkyRenderStateSet(RpAtomic *atomic, RwInt32 state, void *value);
#endif

/* the default callbacks (GameCube) */
RwBool _rpPTankGameCubeCreateCallBack(RpAtomic *atomic, RpPTankData *pTankData, RwInt32 maxPCount,
                                      RwUInt32 dataFlags, RwUInt32 platFlags);
RwBool _rpPTankGameCubeInstanceCallBack(RpAtomic *atomic, RpPTankData *pTankData, RwInt32 actPCount,
                                        RwUInt32 instFlags);
RwBool _rpPTankGameCubeRenderCallBack(RpAtomic *atomic, RpPTankData *pTankData, RwInt32 actPCount);

extern RpPTankCallBacks defaultCB; /* the default callbacks */

/* the engine plugin constructor and destructor, which create and destroy the tank pipeline
 * (GameCube) */
void *PTankOpen(void *object, RwInt32 offset, RwInt32 size);
void *PTankClose(void *object, RwInt32 offset, RwInt32 size);

/* the lighting and render callbacks of the tank pipeline (GameCube) */
void *_rxPTankGameCubeLightingCallback(void *object, RxGameCubePipeData *pipeData);
void *_rxPTankGameCubeRenderCallBack(void *object, RxGameCubePipeData *pipeData);

/* what the default render callback gives the particle kernels in RpPTankData.userData (GameCube):
 * the axes of the particles' plane, the second one inverted */
typedef struct PTankRenderData {
    /* 0x00 */ RwV3d invRight;
    /* 0x0C */ RwV3d invUp;
} PTankRenderData;
CHECK_SIZEOF(PTankRenderData, 0x18);

/* the constants of the particle kernels (GameCube) */
extern const RwUInt32 _rwFifo;    /* the address of the GX vertex FIFO */
extern const RwReal *_rwPNumber1; /* the offsets of a corner from the center: {0.5, -0.5} */
extern const RwReal *_rwConst;    /* the constants of the sine and cosine */

/* the particle kernels (GameCube, hand-written assembly), in pairs without and with a center: a
 * matrix per particle, no per-particle matrix, size or rotation (the constant size or the constant
 * matrix), a size per particle, a rotation per particle with the constant size, and a rotation and
 * a size per particle */
void _rpPTankGameCubeAsmVtxRender_NC_PPM(RwInt32 actPCount, RwUInt32 flags, RpPTankData *pTankData);
void _rpPTankGameCubeAsmVtxRender_CC_PPM(RwInt32 actPCount, RwUInt32 flags, RpPTankData *pTankData);
void _rpPTankGameCubeAsmVtxRender_NC_CS_NR(RwInt32 actPCount, RwUInt32 flags,
                                           RpPTankData *pTankData);
void _rpPTankGameCubeAsmVtxRender_CC_CS_NR(RwInt32 actPCount, RwUInt32 flags,
                                           RpPTankData *pTankData);
void _rpPTankGameCubeAsmVtxRender_NC_PPS_NR(RwInt32 actPCount, RwUInt32 flags,
                                            RpPTankData *pTankData);
void _rpPTankGameCubeAsmVtxRender_CC_PPS_NR(RwInt32 actPCount, RwUInt32 flags,
                                            RpPTankData *pTankData);
void _rpPTankGameCubeAsmVtxRender_NC_CS_PPR(RwInt32 actPCount, RwUInt32 flags,
                                            RpPTankData *pTankData);
void _rpPTankGameCubeAsmVtxRender_CC_CS_PPR(RwInt32 actPCount, RwUInt32 flags,
                                            RpPTankData *pTankData);
void _rpPTankGameCubeAsmVtxRender_NC_PPS_PPR(RwInt32 actPCount, RwUInt32 flags,
                                             RpPTankData *pTankData);
void _rpPTankGameCubeAsmVtxRender_CC_PPS_PPR(RwInt32 actPCount, RwUInt32 flags,
                                             RpPTankData *pTankData);

/* GameCube platform flags: the kernel, the texture coordinate and color sources and normals */

/* The kernel that draws the tank (inferred from the choice in PTankGameCubeSetupRenderCallback):
 * one flag per kernel, by the particle data it reads and whether particles are placed by their
 * center */
#define PTANKPLATFLAGKERNELMATRIX 0x1
#define PTANKPLATFLAGKERNELMATRIXCENTER 0x2
/* no per-particle matrix, size or rotation (the constant size or the constant matrix) */
#define PTANKPLATFLAGKERNELBASIC 0x4
#define PTANKPLATFLAGKERNELBASICCENTER 0x8
#define PTANKPLATFLAGKERNELSIZE 0x10
#define PTANKPLATFLAGKERNELSIZECENTER 0x20
#define PTANKPLATFLAGKERNELROTATE 0x40
#define PTANKPLATFLAGKERNELROTATECENTER 0x80
#define PTANKPLATFLAGKERNELROTATESIZE 0x100
#define PTANKPLATFLAGKERNELROTATESIZECENTER 0x200

/* The color sources (inferred) */
#define PTANKPLATFLAGCOLOR 0x10000       /* a color per particle */
#define PTANKPLATFLAGVTXCOLOR 0x20000    /* a color per corner */
#define PTANKPLATFLAGCNSVTXCOLOR 0x40000 /* the constant corner colors */
/* any of the three color flags above, the constant corner colors among them */
#define PTANKPLATFLAGCOLORSTREAMS                                                                  \
    (PTANKPLATFLAGCOLOR | PTANKPLATFLAGVTXCOLOR | PTANKPLATFLAGCNSVTXCOLOR)
#define PTANKPLATFLAGCNSCOLOR 0x80000 /* the constant color */

/* The texture coordinate sources (inferred) */
#define PTANKPLATFLAGVTX2TEXCOORDS 0x100000    /* two per particle */
#define PTANKPLATFLAGVTX4TEXCOORDS 0x200000    /* four per particle */
#define PTANKPLATFLAGCNSVTX2TEXCOORDS 0x400000 /* the constant two */
#define PTANKPLATFLAGCNSVTX4TEXCOORDS 0x800000 /* the constant four */

#define PTANKPLATFLAGNORMAL 0x1000000 /* a normal per particle */

#ifdef __cplusplus
}
#endif

#endif
