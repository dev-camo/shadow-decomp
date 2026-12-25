#ifndef RW_RPHANIM_H
#define RW_RPHANIM_H

#include "rw/rtanim.h"
#include "layout_check.h"

/* RenderWare hierarchical animation (plugin ID 0x11E): the standard keyframes and the hierarchies
 * they animate; the animations and interpolators come from the animation toolkit. rwcore.h says
 * where the names come from. */

#ifdef __cplusplus
extern "C" {
#endif

/* A quaternion */
typedef struct RtQuat {
    /* 0x0 */ RwV3d imag;
    /* 0xC */ RwReal real;
} RtQuat;
CHECK_SIZEOF(RtQuat, 0x10);

/* A standard keyframe: a rotation and translation at a time, after the frame it follows on the
 * same node (0x24 bytes) */
typedef struct RpHAnimKeyFrame {
    /* 0x00 */ struct RpHAnimKeyFrame *prevFrame;
    /* 0x04 */ RwReal time;
    /* 0x08 */ RtQuat q;
    /* 0x18 */ RwV3d t;
} RpHAnimKeyFrame;
CHECK_SIZEOF(RpHAnimKeyFrame, 0x24);

/* An interpolated frame: the header of the animation interpolator, then the same rotation and
 * translation as a keyframe */
typedef struct RpHAnimInterpFrame {
    /* 0x00 */ RpHAnimKeyFrame *keyFrame1;
    /* 0x04 */ RpHAnimKeyFrame *keyFrame2;
    /* 0x08 */ RtQuat q;
    /* 0x18 */ RwV3d t;
} RpHAnimInterpFrame;
CHECK_SIZEOF(RpHAnimInterpFrame, 0x24);

#define rpID_HANIMPLUGIN 0x11E

/* the ID the plugin's keyframe scheme is registered under with the animation toolkit (inferred) */
#define rpHANIMSTDKEYFRAMETYPEID 0x1

/* The flags of a hierarchy */
typedef enum RpHAnimHierarchyFlag {
    rpHANIMHIERARCHYSUBHIERARCHY = 0x1, /* shares its parent's matrices and node data */
    rpHANIMHIERARCHYNOMATRICES = 0x2,
    rpHANIMHIERARCHYUPDATEMODELLINGMATRICES = 0x1000,
    rpHANIMHIERARCHYUPDATELTMS = 0x2000,
    rpHANIMHIERARCHYLOCALSPACEMATRICES = 0x4000, /* the matrices are in local space */
    rpHANIMHIERARCHYFLAGFORCEENUMSIZEINT = 0x7FFFFFFF
} RpHAnimHierarchyFlag;

/* A node of a hierarchy (0x10 bytes) */
typedef struct RpHAnimNodeInfo {
    /* 0x0 */ RwInt32 nodeID;
    /* 0x4 */ RwInt32 nodeIndex;
    /* 0x8 */ RwInt32 flags;
    /* 0xC */ RwFrame *pFrame;
} RpHAnimNodeInfo;
CHECK_SIZEOF(RpHAnimNodeInfo, 0x10);

/* A hierarchy of animated frames (0x24 bytes) */
typedef struct RpHAnimHierarchy {
    /* 0x00 */ RwInt32 flags; /* rpHANIMHIERARCHY* */
    /* 0x04 */ RwInt32 numNodes;
    /* 0x08 */ RwMatrix *pMatrixArray; /* 16-byte aligned, inside pMatrixArrayUnaligned */
    /* 0x0C */ void *pMatrixArrayUnaligned;
    /* 0x10 */ RpHAnimNodeInfo *pNodeInfo;
    /* 0x14 */ RwFrame *parentFrame;
    /* 0x18 */ struct RpHAnimHierarchy *parentHierarchy;
    /* 0x1C */ RwInt32 rootParentOffset;
    /* 0x20 */ RtAnimInterpolator *currentAnim;
} RpHAnimHierarchy;
CHECK_SIZEOF(RpHAnimHierarchy, 0x24);

/* The data the plugin keeps in each frame */
typedef struct RpHAnimFrameExtension {
    /* 0x0 */ RwInt32 id; /* -1 for none */
    /* 0x4 */ RpHAnimHierarchy *hierarchy;
} RpHAnimFrameExtension;
CHECK_SIZEOF(RpHAnimFrameExtension, 0x8);

/* hierarchies */
RpHAnimHierarchy *RpHAnimHierarchyCreate(RwInt32 numNodes, RwUInt32 *nodeFlags, RwInt32 *nodeIDs,
                                         RpHAnimHierarchyFlag flags, RwInt32 maxInterpKeyFrameSize);
RpHAnimHierarchy *RpHAnimHierarchyDestroy(RpHAnimHierarchy *hierarchy);
/* attaches to the frames by ID */
RpHAnimHierarchy *RpHAnimHierarchyAttach(RpHAnimHierarchy *hierarchy);
RpHAnimHierarchy *RpHAnimFrameGetHierarchy(RwFrame *frame);
RwInt32 RpHAnimFrameGetID(RwFrame *frame);
/* attaches the plugin to the engine and to frames and registers its stream callbacks: TRUE on
 * success (defined in rw/plugin/hanim/rphanim.c) */
RwBool RpHAnimPluginAttach(void);

/* the keyframe scheme */
void RpHAnimKeyFrameApply(RwMatrix *pMatrix, RpHAnimInterpFrame *pVoidIFrame);
void RpHAnimKeyFrameInterpolate(RpHAnimInterpFrame *pVoidOut, RpHAnimKeyFrame *pVoidIn1,
                                RpHAnimKeyFrame *pVoidIn2, RwReal time, void *customData);
void RpHAnimKeyFrameBlend(RpHAnimInterpFrame *pVoidOut, RpHAnimInterpFrame *pVoidIn1,
                          RpHAnimInterpFrame *pVoidIn2, RwReal fAlpha);
RtAnimAnimation *RpHAnimKeyFrameStreamRead(RwStream *stream, RtAnimAnimation *pAnimation);
RwBool RpHAnimKeyFrameStreamWrite(const RtAnimAnimation *pAnimation, RwStream *stream);
RwInt32 RpHAnimKeyFrameStreamGetSize(const RtAnimAnimation *animation);
void RpHAnimKeyFrameMulRecip(RpHAnimKeyFrame *pVoidFrame, RpHAnimKeyFrame *pVoidStart);
void RpHAnimKeyFrameAdd(RpHAnimKeyFrame *pVoidOut, RpHAnimKeyFrame *pVoidIn1,
                        RpHAnimKeyFrame *pVoidIn2);

#ifdef __cplusplus
}
#endif

#endif
