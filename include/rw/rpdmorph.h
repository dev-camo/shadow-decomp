#ifndef RW_RPDMORPH_H
#define RW_RPDMORPH_H

#include "rw/rpworld.h"
#include "layout_check.h"

/* RenderWare delta morph animations (plugin ID 0x122, chunk 0x1E). The type and field names are
 * inferred from the stream format and the code that uses them. */

#ifdef __cplusplus
extern "C" {
#endif

#define rpID_DMORPHPLUGIN 0x122
#define rwID_DMORPHANIMATION 0x1E

/* the plugin's memory hint: event lifetime under the plugin's ID */
#define rwMEMHINT_DMORPH (rwMEMHINTDUR_EVENT | rpID_DMORPHPLUGIN)

/* RpDMorphTarget flags: the vertex streams a target has (the geometry flag bits) */
#define rpDMORPHTARGETPOSITIONS 0x2
#define rpDMORPHTARGETTEXCOORDS 0x4
#define rpDMORPHTARGETPRELIT 0x8
#define rpDMORPHTARGETNORMALS 0x10

/* The run length code of a delta morph target's vertices: each code byte is a run of as many
 * vertices as its low seven bits, which have deltas when its top bit is set. The deltas of those
 * vertices follow one another in the target's streams. The GameCube delta kernels receive the
 * address of this record and read the code and its length through it; the member meanings are
 * inferred from that use and from the stream reader. */
typedef struct rpDMorphRLE {
    /* 0x0 */ RwUInt8 *code;
    /* 0x4 */ RwUInt32 numCodeElements;
    /* 0x8 */ RwUInt32 numDataElements; /* the vertices that have deltas */
    /* 0xC */ void *data;               /* one allocation for the target's delta streams */
} rpDMorphRLE;
CHECK_SIZEOF(rpDMorphRLE, 0x10);

/* A delta morph target of a geometry (0x40 bytes) */
typedef struct RpDMorphTarget {
    /* 0x00 */ RpGeometry *geometry;
    /* 0x04 */ RwChar *name;
    /* 0x08 */ RwUInt32 flags;     /* rpDMORPHTARGET* */
    /* 0x0C */ RwUInt32 field_0xC; /* the geometry lock mode when the target is applied */
    /* 0x10 */ rpDMorphRLE rle;
    /* 0x20 */ RwV3d *positions;
    /* 0x24 */ RwV3d *normals;
    /* 0x28 */ RwRGBA *preLitLum;
    /* 0x2C */ RwTexCoords *texCoords;
    /* 0x30 */ RwSphere boundingSphere;
} RpDMorphTarget;
CHECK_SIZEOF(RpDMorphTarget, 0x40);

/* The delta morph data of a geometry (0x1C bytes) */
typedef struct RpDMorphGeometry {
    /* 0x00 */ RwUInt32 numDMorphTargets;
    /* 0x04 */ RpDMorphTarget *dmorphTargets;
    /* 0x08 */ RwReal *values; /* one per target, allocated after the targets */
    /* GameCube: the instance's streams the morphed vertices start from, indexed like its vertex
     * descriptors (positions, normals, prelit colors, texture coordinates); the instance uses a
     * vertex buffer in their place while the geometry is delta morphed (inferred) */
    /* 0x0C */ void *baseStreams[4];
} RpDMorphGeometry;
CHECK_SIZEOF(RpDMorphGeometry, 0x1C);

extern RwInt32 rpDMorphGeometryDataOffset; /* geometry plugin offset */

#define DMORPHGEOMETRY(geometry)                                                                   \
    (*RWPLUGINOFFSET(RpDMorphGeometry *, geometry, rpDMorphGeometryDataOffset))

#define rpDMORPHNOFRAME 0xFFFFFFFF

/* A key frame (0x14 bytes): the weight goes from startValue to endValue over duration */
typedef struct RpDMorphFrame {
    /* 0x00 */ RwReal startValue;
    /* 0x04 */ RwReal endValue;
    /* 0x08 */ RwReal duration;
    /* 0x0C */ RwReal recipDuration;
    /* 0x10 */ RwUInt32 nextFrame; /* index of the next frame, rpDMORPHNOFRAME for none */
} RpDMorphFrame;
CHECK_SIZEOF(RpDMorphFrame, 0x14);

/* The frames of one delta morph target */
typedef struct RpDMorphFrameList {
    /* 0x0 */ RwUInt32 numFrames;
    /* 0x4 */ RpDMorphFrame *frames;
} RpDMorphFrameList;
CHECK_SIZEOF(RpDMorphFrameList, 0x8);

/* An animation: a frame list per delta morph target, allocated after it */
typedef struct RpDMorphAnimation {
    /* 0x0 */ RwUInt32 numDMorphTargets;
    /* 0x4 */ RpDMorphFrameList *frameLists;
} RpDMorphAnimation;
CHECK_SIZEOF(RpDMorphAnimation, 0x8);

typedef RpAtomic *(*RpDMorphAtomicCallBack)(RpAtomic *atomic, void *data);

/* The animation state of an atomic (0x18 bytes, followed by its frameTimes and frames arrays) */
typedef struct RpDMorphInterpolator {
    /* 0x00 */ RpDMorphAnimation *animation;
    /* 0x04 */ RwReal time;
    /* 0x08 */ RpDMorphFrame **frames; /* the current frame of each target, NULL when done */
    /* 0x0C */ RwReal *frameTimes;     /* the time into it */
    /* 0x10 */ RpDMorphAtomicCallBack callBack; /* called when a frame list loops */
    /* 0x14 */ void *callBackData;
} RpDMorphInterpolator;
CHECK_SIZEOF(RpDMorphInterpolator, 0x18);

/* The delta morph data of an atomic (0xC bytes) */
typedef struct RpDMorphAtomic {
    /* 0x0 */ RwReal *values; /* the weight of each target */
    /* 0x4 */ RpDMorphInterpolator *interpolator;
    /* 0x8 */ RpAtomicCallBackRender renderCallBack; /* the atomic's own, called after morphing */
} RpDMorphAtomic;
CHECK_SIZEOF(RpDMorphAtomic, 0xC);

extern RwInt32 rpDMorphAtomicDataOffset; /* atomic plugin offset */

#define DMORPHATOMIC(atomic) RWPLUGINOFFSET(RpDMorphAtomic, atomic, rpDMorphAtomicDataOffset)

/* GameCube: the header of a delta morph vertex buffer: the GX draw sync token of its last use, then
 * the buffer's resource entry just before the 32-byte aligned streams (inferred) */
typedef struct DMorphVertexBuffer {
    /* 0x0 */ RwUInt16 syncToken;
} DMorphVertexBuffer;
CHECK_SIZEOF(DMorphVertexBuffer, 0x2);

#define DMORPHVERTEXBUFFERENTRY(vertices) (((RwResEntry **)(vertices))[-1])
#define DMORPHVERTEXBUFFER(vertices) ((DMorphVertexBuffer *)(DMORPHVERTEXBUFFERENTRY(vertices) + 1))

/* geometries */
RpGeometry *RpDMorphGeometryCreateDMorphTargets(RpGeometry *geometry, RwUInt32 numDMorphTargets);
RpGeometry *RpDMorphGeometryDestroyDMorphTargets(RpGeometry *geometry);
RpGeometry *RpDMorphGeometryRemoveDMorphTarget(RpGeometry *geometry, RwUInt32 index);
RwUInt32 RpDMorphGeometryGetNumDMorphTargets(const RpGeometry *geometry);

/* atomics */
RpAtomic *RpDMorphAtomicInitialize(RpAtomic *atomic);
RpAtomic *fn_804442A4(RpAtomic *atomic, RwInt32 pipelineIndex);
/* the weight of each target, allocated on first use; NULL if the allocation fails */
RwReal *RpDMorphAtomicGetDMorphValues(RpAtomic *atomic);
/* sets the animation and starts each target at its first frame; NULL stops it */
RpAtomic *RpDMorphAtomicSetAnimation(RpAtomic *atomic, RpDMorphAnimation *animation);
/* advances the animation by delta */
RpAtomic *RpDMorphAtomicAddTime(RpAtomic *atomic, RwReal delta);
RpAtomic *fn_80445CE0(RpAtomic *atomic, RwInt32 pipelineIndex); /* inferred: sets its pipeline */

/* plugin attachment and pipelines */
RwBool RpDMorphPluginAttach(void); /* attaches the plugin to the engine, geometries and atomics */
RwBool _rpDMorphGeometryPluginAttach(void);
RwBool _rpDMorphAtomicPluginAttach(void);
RwBool fn_80445C38(RwInt32 pluginData); /* inferred: creates the plugin's pipelines */
RwBool fn_80445C9C(void);               /* inferred: destroys them */

/* animations */
RpDMorphAnimation *RpDMorphAnimationCreate(RwInt32 numDMorphTargets);
RpDMorphAnimation *RpDMorphAnimationCreateFrames(RpDMorphAnimation *animation, RwUInt32 index,
                                                 RwUInt32 numFrames);
RpDMorphAnimation *RpDMorphAnimationDestroy(RpDMorphAnimation *animation);
RpDMorphAnimation *RpDMorphAnimationStreamRead(RwStream *stream);

#ifdef __cplusplus
}
#endif

#endif
