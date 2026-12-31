#ifndef RW_RPCOLLIS_H
#define RW_RPCOLLIS_H

#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include "layout_check.h"

/* The RenderWare collision plugin (plugin ID 0x11D): a tree that splits the triangles of a
 * geometry or world sector along the axes, read and written as chunk 0x2C. rwcore.h says where the
 * names come from. */

#ifdef __cplusplus
extern "C" {
#endif

#define rpID_COLLISPLUGIN 0x11D
#define rwID_COLLTREE 0x2C

/* rpCollTreeFlags */
#define rpCOLLTREE_TRIANGLEMAP 0x1 /* the tree has its own triangle index map */

/* One side of a split (8 bytes): either another split or a range of triangles (a leaf), with the
 * extent of that side along the split axis. */
typedef struct RpCollSector {
    /* in the left branch, bits 2-3 hold the split axis as a byte offset into an RwV3d */
    /* 0x0 */ RwUInt8 type;
    /* 0x1 */ RwUInt8 contents; /* 0xFF: index is a split, else the leaf's triangle count */
    /* 0x2 */ RwUInt16 index;   /* the split, or the leaf's first triangle */
    /* 0x4 */ RwReal value;
} RpCollSector;
CHECK_SIZEOF(RpCollSector, 0x8);

/* One split of the tree (0x10 bytes). */
typedef struct RpCollSplit {
    /* 0x0 */ RpCollSector leftSector;
    /* 0x8 */ RpCollSector rightSector;
} RpCollSplit;
CHECK_SIZEOF(RpCollSplit, 0x10);

typedef struct RpCollTree {
    /* 0x00 */ RwUInt32 flags; /* rpCOLLTREE_* */
    /* 0x04 */ RwBBox bbox;
    /* 0x1C */ RwUInt16 numEntries;
    /* 0x1E */ RwUInt16 numSplits;
    /* 0x20 */ RpCollSplit *splits;
    /* 0x24 */ RwUInt16 *map;
} RpCollTree;
CHECK_SIZEOF(RpCollTree, 0x28);

/* The plugin data of a geometry or world sector */
typedef struct RpCollisionData {
    /* 0x0 */ RpCollTree *tree; /* NULL if it has none */
} RpCollisionData;
CHECK_SIZEOF(RpCollisionData, 0x4);

/* A triangle met by an intersection test, as passed to the callback. */
typedef struct RpCollisionTriangle {
    /* 0x00 */ RwV3d normal; /* unit length */
    /* 0x0C */ RwV3d point;  /* the first vertex */
    /* 0x18 */ RwInt32 index;
    /* 0x1C */ RwV3d *vertices[3];
} RpCollisionTriangle;
CHECK_SIZEOF(RpCollisionTriangle, 0x28);

/* The shapes that are tested for intersections */
typedef enum RpIntersectType {
    rpINTERSECTNONE = 0,
    rpINTERSECTLINE = 1,
    rpINTERSECTPOINT = 2,
    rpINTERSECTSPHERE = 3,
    rpINTERSECTBOX = 4,
    rpINTERSECTATOMIC = 5,
    rpINTERSECTTYPEFORCEENUMSIZEINT = 0x7FFFFFFF
} RpIntersectType;

/* The shape of an intersection test, by its type */
typedef union RpIntersectData {
    RwLine line;
    RwV3d point;
    RwSphere sphere;
    RwBBox box;
    void *object;
} RpIntersectData;
CHECK_SIZEOF(RpIntersectData, 0x18);

/* An intersection test */
typedef struct RpIntersection {
    /* 0x00 */ RpIntersectData t;
    /* 0x18 */ RpIntersectType type;
} RpIntersection;
CHECK_SIZEOF(RpIntersection, 0x1C);

typedef RpCollisionTriangle *(*RpIntersectionCallBackWorldTriangle)(RpIntersection *intersection,
                                                                    RpWorldSector *sector,
                                                                    RpCollisionTriangle *triangle,
                                                                    RwReal distance, void *data);

/* A component of a vector chosen by an axis stored as a byte offset (0, 4 or 8), the form the
 * sector and collision trees keep their split axes in */
#define RwV3dGetCoord(vector, offset) (*(RwReal *)((RwUInt8 *)&(vector) + (offset)))

/* A box walk of a world's sector tree (inferred): the sectors still to visit */
typedef struct CollWorldBoxIt {
    /* 0x000 */ RwBBox box;
    /* 0x018 */ RpSector *stack[65];
    /* 0x11C */ RpSector **top; /* the current entry; those below it are pending */
} CollWorldBoxIt;
CHECK_SIZEOF(CollWorldBoxIt, 0x120);

/* A pending branch of a box walk of a collision tree, with the faces of the clip box that may cut
 * its triangles (bit 2 * axis: the low face, the next bit: the high face) */
typedef struct RpCollSectorBBoxItNodeInfo {
    /* 0x0 */ RpCollSector *sector;
    /* 0x4 */ RwUInt32 clipFlags;
} RpCollSectorBBoxItNodeInfo;
CHECK_SIZEOF(RpCollSectorBBoxItNodeInfo, 0x8);

/* A box walk of a collision tree */
typedef struct RpCollSectorBBoxIt {
    /* 0x000 */ RpCollTree *tree;
    /* 0x004 */ RwBBox bbox;     /* the branches that meet this box are visited */
    /* 0x01C */ RwBBox clipBBox; /* the triangles of a branch inside this box need no test */
    /* 0x034 */ RpCollSector dummy;
    /* 0x03C */ RpCollSectorBBoxItNodeInfo stack[33];
    /* 0x144 */ RpCollSectorBBoxItNodeInfo *curr;
} RpCollSectorBBoxIt;
CHECK_SIZEOF(RpCollSectorBBoxIt, 0x148);

/* Matching workaround: the two starts are macros. As inline functions their RwBBox copies cost too
 * much for MWCC's C++ inliner (the implicit assignment operator counts at the inline depth limit),
 * so SweepSphereInWorld would call them, while the original inlines both; revisit if a C++ form
 * that inlines is found. They evaluate their arguments more than once: pass plain pointers. */
#define CollWorldBoxItStartMacro(it, world, searchBox)                                             \
    do {                                                                                           \
        (it)->box = *(searchBox);                                                                  \
        (it)->stack[0] = (world)->rootSector;                                                      \
        (it)->top = &(it)->stack[1];                                                               \
    } while (0)

/* Nonzero once a walk of a world's sectors has no entries left (inferred, like the walk) */
#define CollWorldBoxItFinished(it) ((it)->top <= (it)->stack)

/* Moves to the next world sector the box may meet, pushing the left side of each split the box
 * crosses; call while there are entries left */
static inline void CollWorldBoxItNext(CollWorldBoxIt *it) {
    it->top--;
    while ((*it->top)->type >= 0) {
        RpPlaneSector *plane = (RpPlaneSector *)*it->top;

        if (plane->rightValue > RwV3dGetCoord(it->box.sup, plane->type)) {
            *it->top = plane->leftSubTree;
        } else {
            *it->top = plane->rightSubTree;
            if (plane->leftValue >= RwV3dGetCoord(it->box.inf, plane->type)) {
                it->top++;
                *it->top = plane->leftSubTree;
            }
        }
    }
}

/* Starts a box walk of a collision tree: none if the tree is outside searchBox */
#define CollTreeBoxItStartMacro(it, collTree, searchBox, clip)                                     \
    do {                                                                                           \
        if ((collTree)->bbox.inf.x <= (searchBox)->sup.x &&                                        \
            (collTree)->bbox.inf.y <= (searchBox)->sup.y &&                                        \
            (collTree)->bbox.inf.z <= (searchBox)->sup.z &&                                        \
            (collTree)->bbox.sup.x >= (searchBox)->inf.x &&                                        \
            (collTree)->bbox.sup.y >= (searchBox)->inf.y &&                                        \
            (collTree)->bbox.sup.z >= (searchBox)->inf.z) {                                        \
            (it)->tree = (collTree);                                                               \
            (it)->dummy.index = 0;                                                                 \
            (it)->dummy.contents = 0xFF;                                                           \
            if ((collTree)->numSplits == 0) {                                                      \
                (it)->dummy.contents = (collTree)->numEntries;                                     \
            }                                                                                      \
            (it)->bbox = *(searchBox);                                                             \
            (it)->clipBBox = *(clip);                                                              \
            (it)->stack[0].sector = &(it)->dummy;                                                  \
            (it)->stack[0].clipFlags = (((collTree)->bbox.inf.x < (clip)->inf.x) ? 0x1 : 0) |      \
                                       (((collTree)->bbox.inf.y < (clip)->inf.y) ? 0x4 : 0) |      \
                                       (((collTree)->bbox.inf.z < (clip)->inf.z) ? 0x10 : 0) |     \
                                       (((collTree)->bbox.sup.x > (clip)->sup.x) ? 0x2 : 0) |      \
                                       (((collTree)->bbox.sup.y > (clip)->sup.y) ? 0x8 : 0) |      \
                                       (((collTree)->bbox.sup.z > (clip)->sup.z) ? 0x20 : 0);      \
            (it)->curr = &(it)->stack[1];                                                          \
        } else {                                                                                   \
            (it)->curr = (it)->stack;                                                              \
        }                                                                                          \
    } while (0)

/* Nonzero once a walk of a collision tree has no entries left. In the debug build that rwcore.h
 * names this is a function. */
#define RpCollSectorBBoxItFinished(it) ((it)->curr <= (it)->stack)

/* Moves to the next leaf the box may meet, or to a branch inside the clip box (the triangles of its
 * leaves are a single range), and gives its triangles and clip flags; use while there are entries
 * left */
#define CollTreeBoxItNextMacro(it, start, count, flagsOut)                                         \
    do {                                                                                           \
        (it)->curr--;                                                                              \
        for (;;) {                                                                                 \
            RpCollSector *branch_ = (it)->curr->sector;                                            \
            RpCollSplit *split_;                                                                   \
            RwUInt32 axis_;                                                                        \
                                                                                                   \
            if (branch_->contents != 0xFF) {                                                       \
                (start) = branch_->index;                                                          \
                (flagsOut) = (it)->curr->clipFlags;                                                \
                (count) = branch_->contents;                                                       \
                break;                                                                             \
            }                                                                                      \
            if ((it)->curr->clipFlags == 0) {                                                      \
                RpCollSector *first_;                                                              \
                RpCollSector *last_;                                                               \
                                                                                                   \
                split_ = &(it)->tree->splits[branch_->index];                                      \
                first_ = &split_->leftSector;                                                      \
                while (first_->contents == 0xFF) {                                                 \
                    first_ = &(it)->tree->splits[first_->index].leftSector;                        \
                }                                                                                  \
                last_ = &split_->rightSector;                                                      \
                while (last_->contents == 0xFF) {                                                  \
                    last_ = &(it)->tree->splits[last_->index].rightSector;                         \
                }                                                                                  \
                (flagsOut) = 0;                                                                    \
                (start) = first_->index;                                                           \
                (count) = last_->index + last_->contents - first_->index;                          \
                break;                                                                             \
            }                                                                                      \
                                                                                                   \
            split_ = &(it)->tree->splits[branch_->index];                                          \
            axis_ = split_->leftSector.type & 0xC;                                                 \
            if (split_->rightSector.value > RwV3dGetCoord((it)->bbox.sup, axis_)) {                \
                (it)->curr->sector = &split_->leftSector;                                          \
                continue;                                                                          \
            }                                                                                      \
            (it)->curr->sector = &split_->rightSector;                                             \
            if (split_->leftSector.value >= RwV3dGetCoord((it)->bbox.inf, axis_)) {                \
                (it)->curr++;                                                                      \
                (it)->curr->sector = &split_->leftSector;                                          \
                (it)->curr->clipFlags = (it)->curr[-1].clipFlags;                                  \
                if (split_->leftSector.value <= RwV3dGetCoord((it)->clipBBox.sup, axis_)) {        \
                    (it)->curr->clipFlags &= ~(0x2 << (axis_ >> 1));                               \
                }                                                                                  \
                if (split_->rightSector.value >= RwV3dGetCoord((it)->clipBBox.inf, axis_)) {       \
                    (it)->curr[-1].clipFlags &= ~(0x1 << (axis_ >> 1));                            \
                }                                                                                  \
            }                                                                                      \
        }                                                                                          \
    } while (0)

/* collision trees (defined in rw/plugin/collis/ctdata.c) */
RpCollTree *_rpCollTreeCreate(RwUInt16 numEntries, RwUInt16 numSplits, RwBBox *bbox,
                              RwUInt32 flags);
void _rpCollTreeDestroy(RpCollTree *tree); /* frees a tree */
/* its stream size, without its own chunk header */
RwUInt32 _rpCollTreeStreamGetSize(const RpCollTree *tree);
const RpCollTree *_rpCollTreeStreamWrite(const RpCollTree *tree, RwStream *stream);
RpCollTree *_rpCollTreeStreamRead(RwStream *stream);
/* reads a tree in the format older than version 0x36001 */
RpCollTree *_rpCollTreeStreamReadPre36001(RwStream *stream, RwUInt32 numEntries, RwUInt32 numSplits,
                                          RwBBox *bbox, RwBool *failConv);

/* Calls callback for the triangles of a world that meet the intersection primitive (defined in
 * rw/plugin/collis/collquery.c). */
RpWorld *RpCollisionWorldForAllIntersections(RpWorld *world, RpIntersection *intersection,
                                             RpIntersectionCallBackWorldTriangle callback,
                                             void *data);

/* Registers the plugin with the engine, atomics, world sectors and geometries: TRUE on success
 * (defined in rw/plugin/collis/colldata.c) */
RwBool RpCollisionPluginAttach(void);

/* the plugin's registration with the engine, atomics, world sectors and geometries */
extern RwInt32 _rpCollisionNumInstances;       /* open count */
extern RwInt32 _rpCollisionGlobalRefOffset;    /* engine plugin offset */
extern RwInt32 _rpCollisionAtomicRefOffset;    /* atomic plugin offset */
extern RwInt32 _rpCollisionGeometryDataOffset; /* geometry plugin offset */
/* world sector plugin offset (the intersection tests read it there) */
extern RwInt32 _rpCollisionWorldSectorDataOffset;

#ifdef __cplusplus
}
#endif

#endif
