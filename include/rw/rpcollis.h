#ifndef RW_RPCOLLIS_H
#define RW_RPCOLLIS_H

#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include "layout_check.h"

/* The RenderWare collision plugin (plugin ID 0x11D): a tree that splits the triangles of a
 * geometry or world sector along the axes, read and written as chunk 0x2C. The type and field
 * names are inferred from the stream format and the code that uses them. */

#ifdef __cplusplus
extern "C" {
#endif

#define rpID_COLLISPLUGIN 0x11D
#define rwID_COLLTREE 0x2C

/* rpCollTreeFlags */
#define rpCOLLTREE_TRIANGLEMAP 0x1 /* the tree has its own triangle index map */

/* One side of a split (8 bytes): either another split or a range of triangles (a leaf), with the
 * extent of that side along the split axis. */
typedef struct RpCollTreeBranch {
    /* in the left branch, bits 2-3 hold the split axis as a byte offset into an RwV3d */
    /* 0x0 */ RwUInt8 field_0x0;
    /* 0x1 */ RwUInt8 type;   /* 0xFF: index is a split, else the leaf's triangle count */
    /* 0x2 */ RwUInt16 index; /* the split, or the leaf's first triangle */
    /* 0x4 */ RwReal value;
} RpCollTreeBranch;
CHECK_SIZEOF(RpCollTreeBranch, 0x8);

/* One split of the tree (0x10 bytes). */
typedef struct RpCollTreeSplit {
    /* 0x0 */ RpCollTreeBranch left;
    /* 0x8 */ RpCollTreeBranch right;
} RpCollTreeSplit;
CHECK_SIZEOF(RpCollTreeSplit, 0x10);

typedef struct RpCollTree {
    /* 0x00 */ RwUInt32 flags; /* rpCOLLTREE_* */
    /* 0x04 */ RwBBox bbox;
    /* 0x1C */ RwUInt16 numTriangles;
    /* 0x1E */ RwUInt16 numSplits;
    /* 0x20 */ RpCollTreeSplit *splits;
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

/* An intersection primitive (0x1C bytes). */
typedef struct RpIntersection {
    /* 0x00 */ union {
        RwLine line;
        RwSphere sphere;
        RwBBox box;
        void *object;
    } t;
    /* 0x18 */ RwInt32 type; /* rpINTERSECT* */
} RpIntersection;
CHECK_SIZEOF(RpIntersection, 0x1C);

#define rpINTERSECTLINE 1
#define rpINTERSECTSPHERE 3
#define rpINTERSECTBOX 4
#define rpINTERSECTATOMIC 5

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
typedef struct CollTreeBoxEntry {
    /* 0x0 */ RpCollTreeBranch *branch;
    /* 0x4 */ RwUInt32 clipFlags;
} CollTreeBoxEntry;
CHECK_SIZEOF(CollTreeBoxEntry, 0x8);

/* A box walk of a collision tree (inferred) */
typedef struct CollTreeBoxIt {
    /* 0x000 */ RpCollTree *tree;
    /* 0x004 */ RwBBox box;     /* the branches that meet this box are visited */
    /* 0x01C */ RwBBox clipBox; /* the triangles of a branch inside this box need no test */
    /* 0x034 */ RpCollTreeBranch root;
    /* 0x03C */ CollTreeBoxEntry stack[33];
    /* 0x144 */ CollTreeBoxEntry *top;
} CollTreeBoxIt;
CHECK_SIZEOF(CollTreeBoxIt, 0x148);

/* Matching workaround: the two starts are macros. As inline functions their RwBBox copies cost
 * too much for MWCC's C++ inliner (the implicit assignment operator counts at the inline depth
 * limit), so fn_8001EE0C would call them, while the original inlines both; revisit if a C++ form
 * that inlines is found. They evaluate their arguments more than once: pass plain pointers. */
#define CollWorldBoxItStartMacro(it, world, searchBox)                                             \
    do {                                                                                           \
        (it)->box = *(searchBox);                                                                  \
        (it)->stack[0] = (world)->rootSector;                                                      \
        (it)->top = &(it)->stack[1];                                                               \
    } while (0)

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
            (it)->root.index = 0;                                                                  \
            (it)->root.type = 0xFF;                                                                \
            if ((collTree)->numSplits == 0) {                                                      \
                (it)->root.type = (collTree)->numTriangles;                                        \
            }                                                                                      \
            (it)->box = *(searchBox);                                                              \
            (it)->clipBox = *(clip);                                                               \
            (it)->stack[0].branch = &(it)->root;                                                   \
            (it)->stack[0].clipFlags = (((collTree)->bbox.inf.x < (clip)->inf.x) ? 0x1 : 0) |      \
                                       (((collTree)->bbox.inf.y < (clip)->inf.y) ? 0x4 : 0) |      \
                                       (((collTree)->bbox.inf.z < (clip)->inf.z) ? 0x10 : 0) |     \
                                       (((collTree)->bbox.sup.x > (clip)->sup.x) ? 0x2 : 0) |      \
                                       (((collTree)->bbox.sup.y > (clip)->sup.y) ? 0x8 : 0) |      \
                                       (((collTree)->bbox.sup.z > (clip)->sup.z) ? 0x20 : 0);      \
            (it)->top = &(it)->stack[1];                                                           \
        } else {                                                                                   \
            (it)->top = (it)->stack;                                                               \
        }                                                                                          \
    } while (0)

/* Moves to the next leaf the box may meet, or to a branch inside the clip box (the triangles of its
 * leaves are a single range), and gives its triangles and clip flags; use while there are entries
 * left */
#define CollTreeBoxItNextMacro(it, start, count, flagsOut)                                         \
    do {                                                                                           \
        (it)->top--;                                                                               \
        for (;;) {                                                                                 \
            RpCollTreeBranch *branch_ = (it)->top->branch;                                         \
            RpCollTreeSplit *split_;                                                               \
            RwUInt32 axis_;                                                                        \
                                                                                                   \
            if (branch_->type != 0xFF) {                                                           \
                (start) = branch_->index;                                                          \
                (flagsOut) = (it)->top->clipFlags;                                                 \
                (count) = branch_->type;                                                           \
                break;                                                                             \
            }                                                                                      \
            if ((it)->top->clipFlags == 0) {                                                       \
                RpCollTreeBranch *first_;                                                          \
                RpCollTreeBranch *last_;                                                           \
                                                                                                   \
                split_ = &(it)->tree->splits[branch_->index];                                      \
                first_ = &split_->left;                                                            \
                while (first_->type == 0xFF) {                                                     \
                    first_ = &(it)->tree->splits[first_->index].left;                              \
                }                                                                                  \
                last_ = &split_->right;                                                            \
                while (last_->type == 0xFF) {                                                      \
                    last_ = &(it)->tree->splits[last_->index].right;                               \
                }                                                                                  \
                (flagsOut) = 0;                                                                    \
                (start) = first_->index;                                                           \
                (count) = last_->index + last_->type - first_->index;                              \
                break;                                                                             \
            }                                                                                      \
                                                                                                   \
            split_ = &(it)->tree->splits[branch_->index];                                          \
            axis_ = split_->left.field_0x0 & 0xC;                                                  \
            if (split_->right.value > RwV3dGetCoord((it)->box.sup, axis_)) {                       \
                (it)->top->branch = &split_->left;                                                 \
                continue;                                                                          \
            }                                                                                      \
            (it)->top->branch = &split_->right;                                                    \
            if (split_->left.value >= RwV3dGetCoord((it)->box.inf, axis_)) {                       \
                (it)->top++;                                                                       \
                (it)->top->branch = &split_->left;                                                 \
                (it)->top->clipFlags = (it)->top[-1].clipFlags;                                    \
                if (split_->left.value <= RwV3dGetCoord((it)->clipBox.sup, axis_)) {               \
                    (it)->top->clipFlags &= ~(0x2 << (axis_ >> 1));                                \
                }                                                                                  \
                if (split_->right.value >= RwV3dGetCoord((it)->clipBox.inf, axis_)) {              \
                    (it)->top[-1].clipFlags &= ~(0x1 << (axis_ >> 1));                             \
                }                                                                                  \
            }                                                                                      \
        }                                                                                          \
    } while (0)

/* collision trees (defined in rw/fn_80440410.c) */
void fn_80440410(RpCollTree *tree);           /* frees a tree */
RwUInt32 fn_8044043C(const RpCollTree *tree); /* its stream size, without its own chunk header */
const RpCollTree *fn_80440468(const RpCollTree *tree, RwStream *stream); /* writes a tree */
RpCollTree *fn_80440670(RwStream *stream);                               /* reads a tree */
/* reads a tree in the format older than version 0x36001 */
RpCollTree *fn_80440920(RwStream *stream, RwUInt32 numEntries, RwUInt32 numSplits, RwBBox *bbox,
                        RwBool *failConv);

/* Calls callback for the triangles of a world that meet the intersection primitive (defined in
 * rw/fn_80441188.c). */
RpWorld *fn_80442AA4(RpWorld *world, RpIntersection *intersection,
                     RpIntersectionCallBackWorldTriangle callback, void *data);

/* Registers the plugin with the engine, atomics, world sectors and geometries: TRUE on success
 * (defined in rw/fn_80440D28.c) */
RwBool fn_80441028(void);

/* the plugin's registration with the engine, atomics, world sectors and geometries */
extern RwInt32 lbl_805F1410; /* open count */
extern RwInt32 lbl_805F1414; /* engine plugin offset */
extern RwInt32 lbl_805F1418; /* atomic plugin offset */
extern RwInt32 lbl_805F141C; /* geometry plugin offset */
extern RwInt32 lbl_805F1420; /* world sector plugin offset (the intersection tests read it there) */

#ifdef __cplusplus
}
#endif

#endif
