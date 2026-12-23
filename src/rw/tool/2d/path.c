/* RenderWare 2D toolkit paths: building subpaths of lines and curves, flattening curves, locking
 * a path's points into lists for editing and unlocking them into arrays, destroying paths, and
 * reading them from a stream. */
#include "rw/rt2d.h"
#include <string.h>

static RwFreeList _rt2dPathFreeList;

static RwInt32 _rt2dPathFreeListBlockSize = 32;     /* path free list entries per block */
static RwInt32 _rt2dPathFreeListPreallocBlocks = 1; /* path free list blocks to preallocate */

/* The stream path flags */
#define rt2dSTREAMPATHCLOSED 0x1
#define rt2dSTREAMPATHFLAT 0x2
#define rt2dSTREAMPATHNEXT 0x4

/* Destroys one subpath and returns the next */
static Rt2dPath *SubPathDestroy2d(Rt2dPath *path) {
    Rt2dPath *next = path->next;

    if (path->points != NULL) {
        if (path->numPoints == rt2dPATHLOCKED) {
            _rwSListDestroy(path->points);
        } else {
            RwFree(path->points);
        }
    }
    path->points = NULL;
    RwFreeListFree(Rt2dGlobals.pathFreeList, path);
    return next;
}

/* Adds a line to a subpath, averaging the normal at the previous point with the line's; normal_ is
 * the line's unscaled normal (x = dy, y = -dx) */
#define PATHADDLINE(subpath, px, py)                                                               \
    do {                                                                                           \
        RwInt32 numPoints_ = _rwSListGetNumEntries((subpath)->points);                             \
        rt2dPathNode *node_ =                                                                      \
            _rwSListGetNewEntry((subpath)->points, rwMEMHINTDUR_EVENT | rwID_2DPLUGIN);            \
        RwV2d normal_;                                                                             \
        RwReal lengthSq_;                                                                          \
        RwReal length_;                                                                            \
        RwReal recip_;                                                                             \
                                                                                                   \
        node_->type = rt2dLINETO;                                                                  \
        node_->pos.x = (px);                                                                       \
        node_->pos.y = (py);                                                                       \
        normal_.x = (py) - node_[-1].pos.y;                                                        \
        normal_.y = node_[-1].pos.x - (px);                                                        \
        lengthSq_ = normal_.x * normal_.x + normal_.y * normal_.y;                                 \
        length_ = _rwSqrt(lengthSq_);                                                              \
        recip_ = _rwInvSqrt(lengthSq_);                                                            \
        node_->normal.x = normal_.x * recip_;                                                      \
        node_->normal.y = normal_.y * recip_;                                                      \
        node_->dist = node_[-1].dist + length_;                                                    \
        if (numPoints_ > 1) {                                                                      \
            RwReal sumX_;                                                                          \
            RwReal sumY_;                                                                          \
            RwReal scale_;                                                                         \
                                                                                                   \
            sumX_ = node_[-1].normal.x + node_->normal.x;                                          \
            sumY_ = node_[-1].normal.y + node_->normal.y;                                          \
            scale_ = 1.0f / (node_[-1].normal.x * sumX_ + node_[-1].normal.y * sumY_);             \
            node_[-1].normal.x = sumX_ * scale_;                                                   \
            node_[-1].normal.y = sumY_ * scale_;                                                   \
        } else {                                                                                   \
            node_[-1].normal = node_->normal;                                                      \
        }                                                                                          \
    } while (0)

/* Starts a subpath at a point; a subpath that has points continues in a new one */
Rt2dPath *Rt2dPathMoveto(Rt2dPath *path, RwReal x, RwReal y) {
    if (_rwSListGetNumEntries(path->curr->points) == 0) {
        rt2dPathNode *node =
            _rwSListGetNewEntry(path->curr->points, rwMEMHINTDUR_EVENT | rwID_2DPLUGIN);

        node->type = rt2dMOVETO;
        node->pos.x = x;
        node->pos.y = y;
        node->normal.x = 0.0f;
        node->normal.y = 0.0f;
        node->dist = 0.0f;
    } else {
        path->curr->next = Rt2dPathCreate();
        Rt2dPathLock(path->curr->next);
        path->curr = path->curr->next;
        Rt2dPathMoveto(path, x, y);
    }
    return path;
}

Rt2dPath *Rt2dPathLineto(Rt2dPath *path, RwReal x, RwReal y) {
    PATHADDLINE(path->curr, x, y);
    return path;
}

/* Sets a curve point: its type, position, normal and path length, from the point before it;
 * normal_ is the segment's unscaled normal (x = dy, y = -dx) */
#define CURVEPOINT(node, prev, px, py)                                                             \
    do {                                                                                           \
        RwV2d normal_;                                                                             \
        RwReal lengthSq_;                                                                          \
        RwReal length_;                                                                            \
        RwReal recip_;                                                                             \
                                                                                                   \
        (node)->type = rt2dCURVETO;                                                                \
        (node)->pos.x = (px);                                                                      \
        (node)->pos.y = (py);                                                                      \
        normal_.x = (py) - (prev)->pos.y;                                                          \
        normal_.y = (prev)->pos.x - (px);                                                          \
        lengthSq_ = normal_.x * normal_.x + normal_.y * normal_.y;                                 \
        length_ = _rwSqrt(lengthSq_);                                                              \
        recip_ = _rwInvSqrt(lengthSq_);                                                            \
        (node)->normal.x = normal_.x * recip_;                                                     \
        (node)->normal.y = normal_.y * recip_;                                                     \
        (node)->dist = (prev)->dist + length_;                                                     \
    } while (0)

/* Adds a cubic curve through two control points */
Rt2dPath *Rt2dPathCurveto(Rt2dPath *path, RwReal x1, RwReal y1, RwReal x2, RwReal y2, RwReal x3,
                          RwReal y3) {
    RwInt32 numPoints = _rwSListGetNumEntries(path->curr->points);
    rt2dPathNode *node =
        _rwSListGetNewEntries(path->curr->points, 3, rwMEMHINTDUR_EVENT | rwID_2DPLUGIN);

    CURVEPOINT(&node[0], &node[-1], x1, y1);
    if (numPoints > 1) {
        RwReal sumX;
        RwReal sumY;
        RwReal scale;

        sumX = node[-1].normal.x + node[0].normal.x;
        sumY = node[-1].normal.y + node[0].normal.y;
        scale = 1.0f / (node[-1].normal.x * sumX + node[-1].normal.y * sumY);
        node[-1].normal.x = sumX * scale;
        node[-1].normal.y = sumY * scale;
    } else {
        node[-1].normal = node[0].normal;
    }
    CURVEPOINT(&node[1], &node[0], x2, y2);
    CURVEPOINT(&node[2], &node[1], x3, y3);
    path->curr->flat = FALSE;
    return path;
}

/* Closes the current subpath back to its first point */
Rt2dPath *Rt2dPathClose(Rt2dPath *path) {
    Rt2dPath *curr = path->curr;
    RwInt32 numPoints = _rwSListGetNumEntries(curr->points);
    rt2dPathNode *first = _rwSListGetArray(curr->points);
    rt2dPathNode *last = _rwSListGetEntry(curr->points, numPoints - 1);
    RwV2d pos;
    RwV2d normal; /* the closing line's unscaled normal, then the sum of the end points' normals */
    RwReal scale;

    pos = first->pos;
    normal.x = pos.y - last->pos.y;
    normal.y = last->pos.x - pos.x;
    if (normal.x != 0.0f || normal.y != 0.0f) {
        PATHADDLINE(path->curr, pos.x, pos.y);
        first = _rwSListGetArray(curr->points);
        last = _rwSListGetEntry(curr->points, numPoints);
    }
    normal.x = first->normal.x + last->normal.x;
    normal.y = first->normal.y + last->normal.y;
    scale = 1.0f / (first->normal.x * normal.x + first->normal.y * normal.y);
    last->normal.x = normal.x * scale;
    last->normal.y = normal.y * scale;
    first->normal = last->normal;
    curr->closed = TRUE;
    return path;
}

Rt2dPath *_rt2dScratchPath(void) {
    Rt2dPath *path = Rt2dGlobals.scratchPath;

    Rt2dPathDestroy(path->next);
    path->next = NULL;
    _rwSListEmpty(path->points);
    path->closed = FALSE;
    path->flat = TRUE;
    path->curr = path;
    return Rt2dGlobals.scratchPath;
}

/* Splits a cubic curve at its middle into two (name inferred; a function of its own in the PS2
 * release, 0x20F6F0) */
static inline void CurveSplit(const RwV2d *bezier, RwV2d *left, RwV2d *right) {
    RwV2d sum;
    RwV2d middle;

    middle.x = bezier[1].x + bezier[2].x;
    middle.y = bezier[1].y + bezier[2].y;
    middle.x = middle.x * 0.5f;
    middle.y = middle.y * 0.5f;

    sum.x = bezier[0].x + bezier[1].x;
    sum.y = bezier[0].y + bezier[1].y;
    left[1].x = sum.x * 0.5f;
    left[1].y = sum.y * 0.5f;
    sum.x = bezier[3].x + bezier[2].x;
    sum.y = bezier[3].y + bezier[2].y;
    right[2].x = sum.x * 0.5f;
    right[2].y = sum.y * 0.5f;

    sum.x = left[1].x + middle.x;
    sum.y = left[1].y + middle.y;
    left[2].x = sum.x * 0.5f;
    left[2].y = sum.y * 0.5f;
    sum.x = right[2].x + middle.x;
    sum.y = right[2].y + middle.y;
    right[1].x = sum.x * 0.5f;
    right[1].y = sum.y * 0.5f;

    sum.x = left[2].x + right[1].x;
    sum.y = left[2].y + right[1].y;
    left[3].x = sum.x * 0.5f;
    left[3].y = sum.y * 0.5f;

    left[0] = bezier[0];
    right[0] = left[3];
    right[3] = bezier[3];
}

/* Adds a cubic curve as lines, halving it until both control points are within a pixel of the
 * chord or the depth is used up */
static void Flatten2d(Rt2dPath *path, const RwV2d *bezier, RwInt32 depth) {
    RwBool flat = --depth < 0;

    if (flat) {
        PATHADDLINE(path, bezier[3].x, bezier[3].y);
    } else {
        RwV2d chord;
        RwV2d control;
        RwReal chordSq;
        RwReal controlSq;
        RwReal dot;

        chord.x = bezier[3].x - bezier[0].x;
        chord.y = bezier[3].y - bezier[0].y;
        chordSq = chord.x * chord.x + chord.y * chord.y;
        control.x = bezier[1].x - bezier[0].x;
        control.y = bezier[1].y - bezier[0].y;
        controlSq = control.x * control.x + control.y * control.y;
        dot = control.x * chord.x + control.y * chord.y;
        flat = chordSq * (controlSq - Rt2dGlobals.pixelSizeSq) < dot * dot;
        if (flat) {
            control.x = bezier[2].x - bezier[0].x;
            control.y = bezier[2].y - bezier[0].y;
            controlSq = control.x * control.x + control.y * control.y;
            dot = control.x * chord.x + control.y * chord.y;
            flat = chordSq * (controlSq - Rt2dGlobals.pixelSizeSq) < dot * dot;
        }
        if (flat) {
            PATHADDLINE(path, bezier[3].x, bezier[3].y);
        } else {
            RwV2d left[4];
            RwV2d right[4];

            CurveSplit(bezier, left, right);
            Flatten2d(path, left, depth);
            Flatten2d(path, right, depth);
        }
    }
}

/* Adds a subpath's points to a path, with its curves as lines */
Rt2dPath *_rt2dSubPathFlatten(Rt2dPath *flat, const Rt2dPath *path) {
    RwInt32 numPoints;
    const rt2dPathNode *node;
    RwInt32 i;

    Rt2dGlobals.pixelSizeSq = _rt2dGetTolerance();
    if (path->numPoints == rt2dPATHLOCKED) {
        node = _rwSListGetArray(path->points);
    } else {
        node = path->points;
    }
    numPoints =
        path->numPoints == rt2dPATHLOCKED ? _rwSListGetNumEntries(path->points) : path->numPoints;
    for (i = 0; i < numPoints; i++, node++) {
        if (node->type == rt2dCURVETO) {
            RwV2d bezier[4];

            bezier[0] = node[-1].pos;
            bezier[1] = node[0].pos;
            bezier[2] = node[1].pos;
            bezier[3] = node[2].pos;
            Flatten2d(flat, bezier, Rt2dGlobals.field_0x330);
            i += 2;
            node += 2;
        } else if (node->type == rt2dLINETO) {
            PATHADDLINE(flat, node->pos.x, node->pos.y);
        } else {
            *(rt2dPathNode *)_rwSListGetNewEntry(flat->points, rwMEMHINTDUR_EVENT | rwID_2DPATH) =
                *node;
        }
    }
    if (path->closed) {
        Rt2dPathClose(flat);
    }
    return flat;
}

/* Drops the subpaths that hold a single point, freeing them, and returns the rest */
Rt2dPath *_rt2dPathOptimize(Rt2dPath *path) {
    if (path != NULL) {
        RwInt32 numPoints;

        path->next = _rt2dPathOptimize(path->next);
        numPoints = _rwSListGetNumEntries(path->points);
        if (numPoints == 1) {
            path = SubPathDestroy2d(path);
        }
    }
    return path;
}

/* Destroys a subpath and every subpath after it; returns whether one was given */
RwBool Rt2dPathDestroy(Rt2dPath *path) {
    RwBool result = path != NULL;

    if (result) {
        Rt2dPathDestroy(SubPathDestroy2d(path));
    }
    return result;
}

/* Frees a path's points and destroys the subpaths after it, leaving the path empty */
static void rt2dPathDestruct(Rt2dPath *path) {
    if (path->numPoints == rt2dPATHLOCKED) {
        _rwSListDestroy(path->points);
    } else if (path->points != NULL) {
        RwFree(path->points);
    }
    path->points = NULL;
    path->numPoints = 0;
    if (path->next != NULL) {
        rt2dPathDestruct(path->next);
        Rt2dPathDestroy(path->next);
        path->next = NULL;
    }
}

Rt2dPath *Rt2dPathCreate(void) {
    Rt2dPath *path = RwFreeListAlloc(Rt2dGlobals.pathFreeList, rwMEMHINTDUR_EVENT | rwID_2DPATH);

    if (path != NULL) {
        path->points = NULL;
        path->numPoints = 0;
        path->closed = FALSE;
        path->flat = TRUE;
        path->next = NULL;
        path->curr = path;
        path->field_0x10 = 0.0f;
        Rt2dPathLock(path);
    }
    return path;
}

/* Turns the points of each subpath into lists for adding to */
Rt2dPath *Rt2dPathLock(Rt2dPath *path) {
    Rt2dPath *result = path;

    if (path != NULL && path->numPoints != rt2dPATHLOCKED) {
        RwSList *list = _rwSListCreate(sizeof(rt2dPathNode), rwMEMHINTDUR_EVENT | rwID_2DPATH);

        if (list != NULL) {
            void *points;
            RwInt32 numPoints;

            if (path->numPoints == rt2dPATHLOCKED) {
                points = _rwSListGetArray(path->points);
            } else {
                points = path->points;
            }
            /* Written as an if statement like points above, this assignment makes Rt2dPathLock
             * differ from the original in 30 words; points as a conditional expression too, in 16.
             * _rt2dSubPathFlatten selects the same two values and compiles to the same code with
             * either form of either, so it is written like this function. */
            numPoints = path->numPoints == rt2dPATHLOCKED ? _rwSListGetNumEntries(path->points)
                                                          : path->numPoints;
            if (numPoints != 0) {
                void *entries =
                    _rwSListGetNewEntries(list, numPoints, rwMEMHINTDUR_EVENT | rwID_2DPATH);

                if (entries != NULL) {
                    memcpy(entries, points, numPoints * sizeof(rt2dPathNode));
                }
                RwFree(points);
            }
            path->numPoints = rt2dPATHLOCKED;
            path->points = list;
            Rt2dPathLock(path->next);
        } else {
            result = NULL;
        }
    }
    return result;
}

/* Turns the points of each subpath back into arrays */
Rt2dPath *Rt2dPathUnlock(Rt2dPath *path) {
    if (path != NULL && path->numPoints == rt2dPATHLOCKED) {
        RwInt32 numPoints = _rwSListGetNumEntries(path->points);

        path->points = _rwSListToArray(path->points);
        path->numPoints = numPoints;
        Rt2dPathUnlock(path->next);
    }
    return path;
}

void _rt2dPathClose(void) {
    Rt2dPathDestroy(Rt2dGlobals.scratchPath);
    RwFreeListDestroy(Rt2dGlobals.pathFreeList);
    Rt2dGlobals.pathFreeList = NULL;
}

RwBool _rt2dPathOpen(void) {
    Rt2dGlobals.pathFreeList = RwFreeListCreateAndPreallocateSpace(
        sizeof(Rt2dPath), _rt2dPathFreeListBlockSize, 4, _rt2dPathFreeListPreallocBlocks,
        &_rt2dPathFreeList, rwMEMHINTDUR_GLOBAL | rwID_2DPATH);
    Rt2dGlobals.scratchPath = Rt2dPathCreate();
    Rt2dPathLock(Rt2dGlobals.scratchPath);
    return TRUE;
}

/* Reads a subpath's points after its stream header, then the subpaths that follow it */
static Rt2dPath *rt2dPathStreamRead_V0x01(Rt2dPath *path, rt2dStreamPath *header,
                                          RwStream *stream) {
    rt2dPathNode *points;
    RwInt32 i;
    Rt2dPath *subpath;

    rt2dPathDestruct(path);
    path->curr = path;
    path->numPoints = header->numPoints;
    path->closed = header->flags & rt2dSTREAMPATHCLOSED;
    path->flat = (header->flags & rt2dSTREAMPATHFLAT) != 0;
    path->field_0x10 = header->inset;
    points = RwMalloc(path->numPoints * sizeof(rt2dPathNode), rwMEMHINTDUR_EVENT | rwID_2DPATH);
    if (points == NULL) {
        return NULL;
    }
    if (path->numPoints != 0) {
        if (path->numPoints * sizeof(rt2dPathNode) !=
            RwStreamRead(stream, points, path->numPoints * sizeof(rt2dPathNode))) {
            return NULL;
        }
        RwMemLittleEndian32(points, path->numPoints * sizeof(rt2dPathNode));
    }
    for (i = 0; i < header->numPoints; i++) {
        rt2dPathNode *node = &points[i];

        RwMemFloat32ToReal(&node->pos, sizeof(node->pos));
        RwMemFloat32ToReal(&node->normal, sizeof(node->normal));
        RwMemFloat32ToReal(&node->dist, sizeof(node->dist));
    }
    path->points = points;
    if (header->flags & rt2dSTREAMPATHNEXT) {
        if (RwStreamFindChunk(stream, rwID_2DPATH, NULL, NULL)) {
            path->next = Rt2dPathStreamRead(stream);
        } else {
            return NULL;
        }
    }
    for (subpath = path->next; subpath != NULL; subpath = subpath->next) {
        subpath->curr = path;
    }
    return path;
}

/* Reads a path and the subpaths that follow it from a stream,
 * discarding the new path if reading fails */
Rt2dPath *Rt2dPathStreamRead(RwStream *stream) {
    Rt2dPath *result;
    Rt2dPath *path;
    rt2dStreamPath header;

    path = Rt2dPathCreate();
    result = path;
    if (RwStreamRead(stream, &header, sizeof(header)) != sizeof(header)) {
        result = NULL;
    } else {
        RwMemNative32(&header, sizeof(header));
        switch (header.type) {
        case 1:
            result = rt2dPathStreamRead_V0x01(path, &header, stream);
            break;
        }
    }
    if (result == NULL) {
        Rt2dPathDestroy(path);
    }
    return result;
}
