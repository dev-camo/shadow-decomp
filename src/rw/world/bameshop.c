/* RenderWare mesh generation: sorting a build mesh's triangles by material, and turning them into
 * triangle lists or triangle strips. */
#include "rw/rpworld.h"
#include <stdlib.h>
#include <string.h>
#include "layout_check.h"

/* The first attempt at which the strip builder commits triangles; earlier ones only test them */
#define rpTRISTRIPCOMMIT 4

typedef struct TriBinEntry TriBinEntry;
typedef struct Edge Edge;

/* A triangle while strips are built (0x24 bytes) */
struct TriBinEntry {
    /* 0x00 */ RwUInt32 tri; /* the index of the build mesh triangle */
    /* 0x04 */ Edge *edge[3];
    /* 0x10 */ TriBinEntry *next; /* in the list of triangles with as many free neighbours */
    /* 0x14 */ TriBinEntry *prev;
    /* 0x18 */ RwInt32 used;     /* in a strip */
    /* 0x1C */ RwInt32 used2;    /* in the strip of the present attempt */
    /* 0x20 */ RwUInt8 adjCount; /* the free neighbours */
};
CHECK_SIZEOF(struct TriBinEntry, 0x24);

/* An edge shared by up to two triangles (0x10 bytes) */
struct Edge {
    /* 0x0 */ RxVertexIndex v1;
    /* 0x2 */ RxVertexIndex v2;
    /* 0x4 */ TriBinEntry *tri1;
    /* 0x8 */ TriBinEntry *tri2;
    /* 0xC */ Edge *next;
};
CHECK_SIZEOF(struct Edge, 0x10);

/* A list of triangles with as many free neighbours */
typedef struct TriBinList {
    /* 0x0 */ TriBinEntry *head;
} TriBinList;
CHECK_SIZEOF(TriBinList, 0x4);

/* A triangle strip (0x10 bytes) */
typedef struct TriStripListEntry {
    /* 0x0 */ RxVertexIndex *strip;
    /* 0x4 */ RwUInt32 stripLen;
    /* 0x8 */ RwUInt32 stripSize; /* the indices it has room for */
    /* 0xC */ struct TriStripListEntry *next;
} TriStripListEntry;
CHECK_SIZEOF(TriStripListEntry, 0x10);

/* A list of triangle strips */
typedef struct TriStripList {
    /* 0x0 */ TriStripListEntry *head;
} TriStripList;
CHECK_SIZEOF(TriStripList, 0x4);

/* The free lists of the triangles and edges */
typedef struct MeshOpFreeLists {
    /* 0x0 */ RwFreeList *binEntryFreeList;
    /* 0x4 */ RwFreeList *edgeFreeList;
} MeshOpFreeLists;
CHECK_SIZEOF(MeshOpFreeLists, 0x8);

typedef RpMeshHeader *(*RpTriStripMeshCallBack)(RpBuildMesh *buildMesh, void *data);

RpMeshHeader *RpBuildMeshGenerateDefaultTriStrip(RpBuildMesh *buildMesh, void *data);

/* The file's static variables */
typedef struct RpMeshopStatic {
    /* 0x00 */ RpMeshHeader nullMeshHeader; /* of a build mesh without triangles; not freed */
    /* 0x10 */ RpTriStripMeshCallBack meshTristripMethod;
    /* 0x14 */ void *data; /* for the method */
} RpMeshopStatic;
CHECK_SIZEOF(RpMeshopStatic, 0x18);

static RpMeshopStatic MeshopStatic = {{0, 0, 0, 0, 0}, RpBuildMeshGenerateDefaultTriStrip, NULL};

/* Whether a raster's pixel format has alpha */
#define RASTERHASALPHA(raster)                                                                     \
    ((RwRasterGetFormat(raster) & rwRASTERFORMATPIXELFORMATMASK) == rwRASTERFORMAT1555 ||          \
     (RwRasterGetFormat(raster) & rwRASTERFORMATPIXELFORMATMASK) == rwRASTERFORMAT4444 ||          \
     (RwRasterGetFormat(raster) & rwRASTERFORMATPIXELFORMATMASK) == rwRASTERFORMAT8888)

/* qsort comparison of two build mesh triangle pointers: by material, transparency last */
static int SortPolygons(const void *pA, const void *pB) {
    /* The sort order bit of transparent triangles: they sort after the opaque ones */
    static const RwUInt32 transBIT = 16;
    const RpBuildMeshTriangle *const *mtpA = pA;
    const RpBuildMeshTriangle *const *mtpB = pB;
    RpMaterial *materialA = (*mtpA)->material;
    RpMaterial *materialB = (*mtpB)->material;
    RwRaster *rasterA;
    RwRaster *rasterB;
    RwTexture *textureA;
    RwTexture *textureB;
    RwUInt32 orderA = 0;
    RwUInt32 orderB = 0;

    if (materialA == materialB) {
        return 0;
    }
    if (materialA != NULL) {
        textureA = materialA->texture;
        if (textureA != NULL) {
            rasterA = textureA->raster;
            if (RASTERHASALPHA(rasterA)) {
                orderA |= transBIT;
            }
        }
        if (materialA->color.alpha != 0xFF) {
            orderA |= transBIT;
        }
    }
    if (materialB != NULL) {
        textureB = materialB->texture;
        if (textureB != NULL) {
            rasterB = textureB->raster;
            if (RASTERHASALPHA(rasterB)) {
                orderB |= transBIT;
            }
        }
        if (materialB->color.alpha != 0xFF) {
            orderB |= transBIT;
        }
    }

    orderA |= ((*mtpA)->rasterIndex > (*mtpB)->rasterIndex) ? 8 : 0;
    orderB |= ((*mtpA)->rasterIndex < (*mtpB)->rasterIndex) ? 8 : 0;
    orderA |= ((*mtpA)->pipelineIndex > (*mtpB)->pipelineIndex) ? 4 : 0;
    orderB |= ((*mtpA)->pipelineIndex < (*mtpB)->pipelineIndex) ? 4 : 0;
    orderA |= ((*mtpA)->textureIndex > (*mtpB)->textureIndex) ? 2 : 0;
    orderB |= ((*mtpA)->textureIndex < (*mtpB)->textureIndex) ? 2 : 0;
    orderA |= (*mtpA)->matIndex > (*mtpB)->matIndex;
    orderB |= (*mtpA)->matIndex < (*mtpB)->matIndex;
    return orderA - orderB;
}

/* Whether a vertex is in a bit set of vertices */
#define VERTEXUSED(used, vertex) ((used)[(vertex) >> 5] & (1 << ((vertex) & 0x1F)))
#define VERTEXUSE(used, vertex) ((used)[(vertex) >> 5] |= 1 << ((vertex) & 0x1F))

/* Reorders a triangle list mesh in passes, each taking only triangles whose vertices no earlier
 * triangle of the pass uses */
static RpMesh *SortPolygonsInTriListMesh(RpMesh *mesh, RpMeshHeader *meshHeader, void *data) {
    RwUInt32 *vertexTagBuffer;
    RwUInt32 maxVertex = 0; /* the OR of all indices: an upper bound of the highest one */
    RwUInt32 i;
    RwUInt32 numTriangles = mesh->numIndices / 3;
    RxVertexIndex *indices = mesh->indices;
    RxVertexIndex *oldIndices;
    RwUInt32 arraySize;
    RwUInt32 outIndex;
    RwUInt32 inIndex;

    for (i = 0; i < mesh->numIndices; i++) {
        maxVertex |= indices[i];
    }
    vertexTagBuffer = RwMalloc((maxVertex + 0x1F) >> 3, rwMEMHINTDUR_FUNCTION | rwID_MESHMODULE);
    if (vertexTagBuffer != NULL) {
        arraySize = mesh->numIndices * sizeof(RxVertexIndex);
        oldIndices = RwMalloc(arraySize, rwMEMHINTDUR_FUNCTION | rwID_MESHMODULE);
        if (oldIndices != NULL) {
            memcpy(oldIndices, indices, arraySize);
            outIndex = 0;
            while (outIndex < numTriangles) {
                RwUInt8 *cs = (RwUInt8 *)vertexTagBuffer;
                RwUInt32 count = (maxVertex + 0x1F) >> 3;
                RxVertexIndex *testInds;

                while (count--) {
                    *cs++ = 0;
                }
                for (inIndex = 0; inIndex < numTriangles; inIndex++) {
                    testInds = &oldIndices[inIndex * 3];
                    if ((testInds[0] & testInds[1] & testInds[2]) != 0xFFFF &&
                        !VERTEXUSED(vertexTagBuffer, testInds[0]) &&
                        !VERTEXUSED(vertexTagBuffer, testInds[1]) &&
                        !VERTEXUSED(vertexTagBuffer, testInds[2])) {
                        VERTEXUSE(vertexTagBuffer, testInds[0]);
                        VERTEXUSE(vertexTagBuffer, testInds[1]);
                        VERTEXUSE(vertexTagBuffer, testInds[2]);
                        indices[0] = testInds[0];
                        indices[1] = testInds[1];
                        indices[2] = testInds[2];
                        indices += 3;
                        testInds[0] = testInds[1] = testInds[2] = 0xFFFF;
                        outIndex++;
                    }
                }
            }
            RwFree(oldIndices);
        }
        RwFree(vertexTagBuffer);
        return mesh;
    }
    return mesh;
}

/* Finds the edge that another triangle added from v2 to v1, or adds the one from v1 to v2 for the
 * triangle tri. The compiler expanded this function in TriStripBinEntryArrayCreate. A debug build
 * of another GameCube game with this version of the library has it as a function of its own, with
 * this name and these parameters. */
static inline Edge *TriStripAddEdge(RwFreeList *edgeFreeList, Edge **edgelist, RxVertexIndex v1,
                                    RxVertexIndex v2, RwUInt32 tri, TriBinEntry **binEntryArray) {
    Edge *temp = *edgelist;
    Edge *newEdge;

    while (temp != NULL) {
        if (v1 == temp->v2 && v2 == temp->v1 && temp->tri2 == NULL) {
            temp->tri1->adjCount++;
            binEntryArray[tri]->adjCount++;
            temp->tri2 = binEntryArray[tri];
            return temp;
        }
        temp = temp->next;
    }
    newEdge = RwFreeListAlloc(edgeFreeList, rwMEMHINTDUR_EVENT | rwID_MESHMODULE);
    newEdge->v1 = v1;
    newEdge->v2 = v2;
    newEdge->tri1 = binEntryArray[tri];
    newEdge->tri2 = NULL;
    newEdge->next = *edgelist;
    *edgelist = newEdge;
    return newEdge;
}

/* Frees the bin entries of TriStripBinEntryArrayCreate and their edges; the result is always NULL.
 * The compiler expanded this function in TriStripStripTris. The North American Xbox release has it
 * as a function of its own (0x002D4EF0). A debug build of another GameCube game with this version
 * of the library has it as a function of its own, too, with this name and these parameters. */
static inline TriBinEntry **TriStripBinEntryArrayDestroy(RwUInt32 numTris,
                                                         MeshOpFreeLists *meshOpFreeLists,
                                                         Edge *edge, TriBinEntry **binEntryArray) {
    RwUInt32 i;

    while (edge != NULL) {
        Edge *next = edge->next;

        RwFreeListFree(meshOpFreeLists->edgeFreeList, edge);
        edge = next;
    }
    RwFreeListDestroy(meshOpFreeLists->edgeFreeList);
    meshOpFreeLists->edgeFreeList = NULL;
    for (i = 0; i < numTris; i++) {
        RwFreeListFree(meshOpFreeLists->binEntryFreeList, binEntryArray[i]);
        binEntryArray[i] = NULL;
    }
    RwFreeListDestroy(meshOpFreeLists->binEntryFreeList);
    meshOpFreeLists->binEntryFreeList = NULL;
    RwFree(binEntryArray);
    return NULL;
}

/* Creates the bin entries of numTris triangles and the edges between them */
static TriBinEntry **TriStripBinEntryArrayCreate(RwUInt32 numTris, MeshOpFreeLists *meshOpFreeLists,
                                                 Edge **edgelist, RpBuildMeshTriangle *triList) {
    TriBinEntry **binEntryArray;
    RwUInt32 i;

    binEntryArray = RwMalloc(numTris * sizeof(TriBinEntry *), rwMEMHINTDUR_EVENT | rwID_MESHMODULE);
    meshOpFreeLists->binEntryFreeList =
        RwFreeListCreate(sizeof(TriBinEntry), numTris, 4, rwMEMHINTDUR_EVENT | rwID_MESHMODULE);
    meshOpFreeLists->edgeFreeList =
        RwFreeListCreate(sizeof(Edge), (numTris >> 1) + 1, 4, rwMEMHINTDUR_EVENT | rwID_MESHMODULE);

    for (i = 0; i < numTris; i++) {
        binEntryArray[i] = RwFreeListAlloc(meshOpFreeLists->binEntryFreeList,
                                           rwMEMHINTDUR_EVENT | rwID_MESHMODULE);
        binEntryArray[i]->adjCount = 0;
        binEntryArray[i]->tri = i;
        binEntryArray[i]->prev = NULL;
        binEntryArray[i]->next = NULL;
        binEntryArray[i]->used = FALSE;
        binEntryArray[i]->edge[0] =
            TriStripAddEdge(meshOpFreeLists->edgeFreeList, edgelist, triList[i].vertIndex[0],
                            triList[i].vertIndex[1], i, binEntryArray);
        binEntryArray[i]->edge[1] =
            TriStripAddEdge(meshOpFreeLists->edgeFreeList, edgelist, triList[i].vertIndex[1],
                            triList[i].vertIndex[2], i, binEntryArray);
        binEntryArray[i]->edge[2] =
            TriStripAddEdge(meshOpFreeLists->edgeFreeList, edgelist, triList[i].vertIndex[2],
                            triList[i].vertIndex[0], i, binEntryArray);
    }
    return binEntryArray;
}

/* Whether an edge joins two vertices, in either direction */
#define TRISTRIPEDGEJOINS(edge, a, b)                                                              \
    (((edge)->v1 == (a) && (edge)->v2 == (b)) || ((edge)->v1 == (b) && (edge)->v2 == (a)))

/* The edge of a triangle that joins two vertices, or NULL. The compiler expanded this function in
 * TriStripFollow. A debug build of another GameCube game with this version of the library has it as
 * a function of its own, with this name and these parameters. */
static inline Edge *TriStripGetTriEdge(TriBinEntry *binEntry, RxVertexIndex v1, RxVertexIndex v2) {
    if (TRISTRIPEDGEJOINS(binEntry->edge[0], v1, v2)) {
        return binEntry->edge[0];
    }
    if (TRISTRIPEDGEJOINS(binEntry->edge[1], v1, v2)) {
        return binEntry->edge[1];
    }
    if (TRISTRIPEDGEJOINS(binEntry->edge[2], v1, v2)) {
        return binEntry->edge[2];
    }
    return NULL;
}

/* Takes a triangle out of the list of triangles with as many neighbours */
#define TRISTRIPUNLINK(binListArray, tri)                                                          \
    do {                                                                                           \
        if ((binListArray)[(tri)->adjCount].head == (tri)) {                                       \
            (binListArray)[(tri)->adjCount].head = (binListArray)[(tri)->adjCount].head->next;     \
            if ((binListArray)[(tri)->adjCount].head != NULL) {                                    \
                (binListArray)[(tri)->adjCount].head->prev = NULL;                                 \
            }                                                                                      \
        } else {                                                                                   \
            if ((tri)->next != NULL) {                                                             \
                (tri)->next->prev = (tri)->prev;                                                   \
            }                                                                                      \
            if ((tri)->prev != NULL) {                                                             \
                (tri)->prev->next = (tri)->next;                                                   \
            }                                                                                      \
        }                                                                                          \
    } while (0)

/* Puts a triangle at the head of the list of triangles with as many neighbours */
#define TRISTRIPLINK(binListArray, tri)                                                            \
    do {                                                                                           \
        (tri)->next = (binListArray)[(tri)->adjCount].head;                                        \
        if ((tri)->next != NULL) {                                                                 \
            (tri)->next->prev = (tri);                                                             \
        }                                                                                          \
        (binListArray)[(tri)->adjCount].head = (tri);                                              \
        (tri)->prev = NULL;                                                                        \
    } while (0)

/* Marks a triangle as stripped. A testing attempt only sets used2; a committing one sets used,
 * takes the triangle out of its list and moves each neighbour still free to the list with one
 * neighbour fewer. */
static void TriStripMarkTriUsed(TriBinEntry *tri, TriBinList *binListArray,
                                RwInt32 currentAttempt) {
    RwUInt8 i;
    TriBinEntry *newTri;

    if (currentAttempt < rpTRISTRIPCOMMIT) {
        tri->used2 = TRUE;
        return;
    }
    tri->used = TRUE;
    TRISTRIPUNLINK(binListArray, tri);
    for (i = 0; i < 3; i++) {
        newTri = NULL;
        if (tri->edge[i]->tri1 != NULL && tri->edge[i]->tri1 != tri && !tri->edge[i]->tri1->used) {
            newTri = tri->edge[i]->tri1;
        } else if (tri->edge[i]->tri2 != NULL && !tri->edge[i]->tri2->used) {
            newTri = tri->edge[i]->tri2;
        }
        if (newTri != NULL) {
            TRISTRIPUNLINK(binListArray, newTri);
            newTri->adjCount--;
            TRISTRIPLINK(binListArray, newTri);
        }
    }
}

/* How many triangles at an edge are not in a strip yet */
#define TRISTRIPNUMFREE(edge)                                                                      \
    (((edge)->tri1 != NULL && !(edge)->tri1->used) + ((edge)->tri2 != NULL && !(edge)->tri2->used))

/* How many triangles at an edge the present attempt has not used yet */
#define TRISTRIPNUMUNTESTED(edge)                                                                  \
    (((edge)->tri1 != NULL && !(edge)->tri1->used2) +                                              \
     ((edge)->tri2 != NULL && !(edge)->tri2->used2))

/* Extends a strip across nextEdge: the number of triangles it adds */
static RwUInt32 TriStripFollow(TriStripListEntry *strip, Edge *nextEdge, TriBinList *binListArray,
                               RpBuildMeshTriangle *triList, RwInt32 currentAttempt) {
    RwUInt32 addedTris = 0;
    Edge *prevEdge;
    Edge *otherEdge = NULL;
    /* No code sets these two flags, but the tests below have them as their third operands: the
     * results pass through a second register (USA (GUPE8P): r12 to r11 at 0x8045D63C, r8 to r9 at
     * 0x8045D774). The debug build named above has both variables. */
    RwBool nextIsLast = FALSE;
    RwBool otherIsLast = FALSE;
    RwBool turnResult;
    TriBinEntry *bestTri;
    RxVertexIndex v3;
    RwInt32 nextEdgeIndex;

    while (nextEdge != NULL) {
        bestTri = NULL;
        nextEdgeIndex = -1;
        if (currentAttempt < rpTRISTRIPCOMMIT) {
            if (nextEdge->tri1 != NULL && !nextEdge->tri1->used2) {
                bestTri = nextEdge->tri1;
            } else if (nextEdge->tri2 != NULL && !nextEdge->tri2->used2) {
                bestTri = nextEdge->tri2;
            }
        } else {
            if (nextEdge->tri1 != NULL && !nextEdge->tri1->used) {
                bestTri = nextEdge->tri1;
            } else if (nextEdge->tri2 != NULL && !nextEdge->tri2->used) {
                bestTri = nextEdge->tri2;
            }
        }
        if (bestTri == NULL) {
            return addedTris;
        }
        addedTris++;
        TriStripMarkTriUsed(bestTri, binListArray, currentAttempt);

        if (nextEdge == bestTri->edge[0]) {
            nextEdgeIndex = 0;
        } else if (nextEdge == bestTri->edge[1]) {
            nextEdgeIndex = 1;
        } else if (nextEdge == bestTri->edge[2]) {
            nextEdgeIndex = 2;
        }
        /* the new vertex: the far end of the edge after the entry edge */
        if (bestTri->edge[(nextEdgeIndex + 1) % 3]->tri1 == bestTri) {
            v3 = bestTri->edge[(nextEdgeIndex + 1) % 3]->v2;
        } else {
            v3 = bestTri->edge[(nextEdgeIndex + 1) % 3]->v1;
        }

        /* the edge across which the strip continues: from its last vertex to the new one */
        prevEdge = nextEdge;
        nextEdge = TriStripGetTriEdge(bestTri, strip->strip[strip->stripLen - 1], v3);
        if (currentAttempt < rpTRISTRIPCOMMIT) {
            turnResult = nextEdge == NULL || TRISTRIPNUMUNTESTED(nextEdge) == 0 || nextIsLast;
        } else {
            turnResult = nextEdge == NULL || TRISTRIPNUMFREE(nextEdge) == 0 || nextIsLast;
        }

        if (turnResult) {
            /* turn across the triangle's third edge, which costs a repeated vertex */
            if (bestTri->edge[0] != prevEdge && bestTri->edge[0] != nextEdge) {
                otherEdge = bestTri->edge[0];
            } else if (bestTri->edge[1] != prevEdge && bestTri->edge[1] != nextEdge) {
                otherEdge = bestTri->edge[1];
            } else if (bestTri->edge[2] != prevEdge && bestTri->edge[2] != nextEdge) {
                otherEdge = bestTri->edge[2];
            }
            if (currentAttempt < rpTRISTRIPCOMMIT) {
                turnResult =
                    otherEdge != NULL && TRISTRIPNUMUNTESTED(otherEdge) != 0 && !otherIsLast;
            } else {
                turnResult = otherEdge != NULL && TRISTRIPNUMFREE(otherEdge) != 0 && !otherIsLast;
            }
            if (turnResult) {
                if (strip->stripLen % 2) {
                    strip->strip[strip->stripLen] = v3;
                    strip->stripLen++;
                    nextEdge = NULL;
                } else {
                    strip->strip[strip->stripLen] = strip->strip[strip->stripLen - 2];
                    strip->stripLen++;
                    strip->strip[strip->stripLen] = v3;
                    strip->stripLen++;
                    nextEdge = otherEdge;
                }
            } else {
                strip->strip[strip->stripLen] = v3;
                strip->stripLen++;
                nextEdge = NULL;
            }
        } else {
            strip->strip[strip->stripLen] = v3;
            strip->stripLen++;
        }
    }
    return addedTris;
}

/* Builds the strips of numTris triangles. With preprocess, each starting triangle is stripped on
 * trial from all three edges and then from the best of them; otherwise from the most promising edge
 * at once. */
static RwBool TriStripStripTris(RpBuildMeshTriangle *triList, RwUInt32 numTris,
                                TriStripList *stripList, RwBool preprocess) {
    Edge *edgelist = NULL;
    TriStripListEntry *newStrip;
    TriStripListEntry *buildStrip;
    TriStripListEntry *revBuildStrip;
    RwUInt32 i;
    RwUInt32 j;
    RwUInt32 trisUsed = 0;
    RwUInt32 trisUsedTemp;
    TriBinList binListArray[4];
    TriBinEntry **binEntryArray;
    Edge *nextEdge = NULL;
    Edge *firstEdge = NULL;
    RwUInt32 offset;
    RwUInt32 cacheOffset;
    MeshOpFreeLists meshOpFreeLists;
    RwInt32 bestOffset;
    RwInt32 currentAttempt;
    RwUInt32 bestSize;
    RwBool testResult;
    RwUInt32 tri;
    RpBuildMeshTriangle *source;

    binListArray[0].head = NULL;
    binListArray[1].head = NULL;
    binListArray[2].head = NULL;
    binListArray[3].head = NULL;
    meshOpFreeLists.binEntryFreeList = NULL;
    meshOpFreeLists.edgeFreeList = NULL;
    binEntryArray = TriStripBinEntryArrayCreate(numTris, &meshOpFreeLists, &edgelist, triList);
    for (i = 0; i < numTris; i++) {
        TRISTRIPLINK(binListArray, binEntryArray[i]);
    }

    buildStrip = RwFreeListAlloc(RPMESHGLOBAL(triStripListEntryFreeList),
                                 rwMEMHINTDUR_FUNCTION | rwID_MESHMODULE);
    buildStrip->stripSize = numTris * 2 + 2;
    buildStrip->stripLen = 0;
    buildStrip->strip =
        RwMalloc(buildStrip->stripSize * sizeof(RwUInt32), rwMEMHINTDUR_FUNCTION | rwID_MESHMODULE);
    revBuildStrip = RwFreeListAlloc(RPMESHGLOBAL(triStripListEntryFreeList),
                                    rwMEMHINTDUR_FUNCTION | rwID_MESHMODULE);
    revBuildStrip->stripSize = numTris * 2 + 2;
    revBuildStrip->stripLen = 0;
    revBuildStrip->strip = RwMalloc(revBuildStrip->stripSize * sizeof(RwUInt32),
                                    rwMEMHINTDUR_FUNCTION | rwID_MESHMODULE);

    while (trisUsed < numTris) {
        bestSize = 0;
        currentAttempt = preprocess ? 0 : 3;

        if (binListArray[0].head != NULL) {
            /* a triangle without neighbours is a strip of its own */
            tri = binListArray[0].head->tri;
            newStrip = RwFreeListAlloc(RPMESHGLOBAL(triStripListEntryFreeList),
                                       rwMEMHINTDUR_EVENT | rwID_MESHMODULE);
            newStrip->next = stripList->head;
            stripList->head = newStrip;
            newStrip->stripSize = 3;
            newStrip->stripLen = 3;
            newStrip->strip = RwMalloc(3 * sizeof(RwUInt32), rwMEMHINTDUR_EVENT | rwID_MESHMODULE);
            newStrip->strip[0] = triList[tri].vertIndex[0];
            newStrip->strip[1] = triList[tri].vertIndex[1];
            newStrip->strip[2] = triList[tri].vertIndex[2];
            binListArray[0].head->used = TRUE;
            binListArray[0].head->used2 = TRUE;
            binListArray[0].head = binListArray[0].head->next;
            if (binListArray[0].head != NULL) {
                binListArray[0].head->prev = NULL;
            }
            trisUsed++;
        } else {
            /* start from a triangle with the fewest neighbours */
            j = 1;
            while (binListArray[j].head == NULL) {
                j++;
            }

            /* start along two edges that both lead on, or else the most promising one */
            if (TRISTRIPNUMFREE(binListArray[j].head->edge[2]) >= 2 &&
                TRISTRIPNUMFREE(binListArray[j].head->edge[1]) >= 2) {
                offset = 1;
            } else if (TRISTRIPNUMFREE(binListArray[j].head->edge[0]) >= 2 &&
                       TRISTRIPNUMFREE(binListArray[j].head->edge[2]) >= 2) {
                offset = 2;
            } else if (TRISTRIPNUMFREE(binListArray[j].head->edge[1]) >= 2 &&
                       TRISTRIPNUMFREE(binListArray[j].head->edge[0]) >= 2) {
                offset = 0;
            } else if (TRISTRIPNUMFREE(binListArray[j].head->edge[0]) >
                       TRISTRIPNUMFREE(binListArray[j].head->edge[1])) {
                if (TRISTRIPNUMFREE(binListArray[j].head->edge[0]) >
                    TRISTRIPNUMFREE(binListArray[j].head->edge[2])) {
                    offset = 2;
                } else {
                    offset = 1;
                }
            } else {
                if (TRISTRIPNUMFREE(binListArray[j].head->edge[1]) >
                    TRISTRIPNUMFREE(binListArray[j].head->edge[2])) {
                    offset = 0;
                } else {
                    offset = 1;
                }
            }

            trisUsedTemp = trisUsed;
            cacheOffset = offset;
            bestOffset = offset;
            for (;;) {
                /* each attempt starts over from the triangles stripped so far */
                trisUsed = trisUsedTemp;
                for (i = 0; i < numTris; i++) {
                    binEntryArray[i]->used2 = binEntryArray[i]->used;
                }
                switch (currentAttempt++) {
                case 0:
                    offset = cacheOffset % 3;
                    break;
                case 1:
                    offset = (cacheOffset + 1) % 3;
                    break;
                case 2:
                    offset = (cacheOffset + 2) % 3;
                    break;
                default:
                    offset = bestOffset;
                    break;
                }
                switch (offset) {
                case 0:
                    nextEdge = binListArray[j].head->edge[1];
                    firstEdge = binListArray[j].head->edge[0];
                    break;
                case 1:
                    nextEdge = binListArray[j].head->edge[2];
                    firstEdge = binListArray[j].head->edge[1];
                    break;
                case 2:
                    nextEdge = binListArray[j].head->edge[0];
                    firstEdge = binListArray[j].head->edge[2];
                    break;
                }

                source = &triList[binListArray[j].head->tri];
                buildStrip->strip[0] = source->vertIndex[offset % 3];
                buildStrip->strip[1] = source->vertIndex[(offset + 1) % 3];
                buildStrip->strip[2] = source->vertIndex[(offset + 2) % 3];
                buildStrip->stripLen = 3;
                TriStripMarkTriUsed(binListArray[j].head, binListArray, currentAttempt);
                trisUsed++;
                trisUsed +=
                    TriStripFollow(buildStrip, nextEdge, binListArray, triList, currentAttempt);

                if (currentAttempt < rpTRISTRIPCOMMIT) {
                    testResult = TRISTRIPNUMUNTESTED(firstEdge) > 0;
                } else {
                    testResult = TRISTRIPNUMFREE(firstEdge) > 0;
                }
                if (testResult) {
                    /* the strip also extends backwards from the starting triangle */
                    revBuildStrip->strip[0] = buildStrip->strip[1];
                    revBuildStrip->strip[1] = buildStrip->strip[0];
                    revBuildStrip->stripLen = 2;
                    trisUsed += TriStripFollow(revBuildStrip, firstEdge, binListArray, triList,
                                               currentAttempt);
                    if (revBuildStrip->stripLen % 2) {
                        revBuildStrip->strip[revBuildStrip->stripLen] =
                            revBuildStrip->strip[revBuildStrip->stripLen - 2];
                        revBuildStrip->stripLen++;
                    }
                    if (trisUsed > bestSize) {
                        bestSize = trisUsed;
                        bestOffset = offset;
                    }
                    if (currentAttempt >= rpTRISTRIPCOMMIT) {
                        newStrip = RwFreeListAlloc(RPMESHGLOBAL(triStripListEntryFreeList),
                                                   rwMEMHINTDUR_EVENT | rwID_MESHMODULE);
                        newStrip->next = stripList->head;
                        stripList->head = newStrip;
                        newStrip->stripSize = buildStrip->stripLen + revBuildStrip->stripLen - 2;
                        newStrip->stripLen = 0;
                        newStrip->strip = RwMalloc(newStrip->stripSize * sizeof(RwUInt32),
                                                   rwMEMHINTDUR_EVENT | rwID_MESHMODULE);
                        /* the backward strip reversed, without the starting edge */
                        while (revBuildStrip->stripLen > 2) {
                            newStrip->strip[newStrip->stripLen] =
                                revBuildStrip->strip[revBuildStrip->stripLen - 1];
                            newStrip->stripLen++;
                            revBuildStrip->stripLen--;
                        }
                        /* copies twice the forward vertices' bytes, as the original does */
                        memcpy(&newStrip->strip[newStrip->stripLen], buildStrip->strip,
                               buildStrip->stripLen * sizeof(RwUInt32));
                        newStrip->stripLen = newStrip->stripSize;
                        break;
                    }
                } else {
                    if (trisUsed > bestSize) {
                        bestSize = trisUsed;
                        bestOffset = offset;
                    }
                    if (currentAttempt >= rpTRISTRIPCOMMIT) {
                        newStrip = RwFreeListAlloc(RPMESHGLOBAL(triStripListEntryFreeList),
                                                   rwMEMHINTDUR_EVENT | rwID_MESHMODULE);
                        newStrip->next = stripList->head;
                        stripList->head = newStrip;
                        newStrip->stripSize = buildStrip->stripLen;
                        newStrip->stripLen = buildStrip->stripLen;
                        newStrip->strip = RwMalloc(buildStrip->stripLen * sizeof(RwUInt32),
                                                   rwMEMHINTDUR_EVENT | rwID_MESHMODULE);
                        memcpy(newStrip->strip, buildStrip->strip,
                               buildStrip->stripLen * sizeof(RwUInt32));
                        break;
                    }
                }
            }
        }
    }

    RwFree(revBuildStrip->strip);
    revBuildStrip->strip = NULL;
    RwFreeListFree(RPMESHGLOBAL(triStripListEntryFreeList), revBuildStrip);
    RwFree(buildStrip->strip);
    buildStrip->strip = NULL;
    RwFreeListFree(RPMESHGLOBAL(triStripListEntryFreeList), buildStrip);
    TriStripBinEntryArrayDestroy(numTris, &meshOpFreeLists, edgelist, binEntryArray);
    return TRUE;
}

/* Joins a list of strips into one, linking each to the next with repeated vertices. With
 * maintainWinding, a join keeps the winding of the strip it adds. */
static RwBool TriStripJoin(TriStripList *stripList, RwBool maintainWinding) {
    RwUInt32 i;
    RwUInt32 j;
    TriStripListEntry *newStrip;
    TriStripListEntry *stripPtr;
    TriStripListEntry *next;
    TriStripListEntry *tempStrip;
    TriStripListEntry *tempStrip2;

    if (stripList->head == NULL) {
        return FALSE;
    }
    newStrip = RwFreeListAlloc(RPMESHGLOBAL(triStripListEntryFreeList),
                               rwMEMHINTDUR_EVENT | rwID_MESHMODULE);
    newStrip->stripLen = 0;
    newStrip->stripSize = 0;

    /* room for every strip plus six indices each (a join adds at most three) */
    stripPtr = stripList->head;
    while (stripPtr != NULL) {
        newStrip->stripSize += stripPtr->stripLen + 6;
        stripPtr = stripPtr->next;
    }
    /* four bytes per 16-bit index, as the original allocates */
    newStrip->strip =
        RwMalloc(sizeof(RwUInt32) * newStrip->stripSize, rwMEMHINTDUR_EVENT | rwID_MESHMODULE);

    stripPtr = stripList->head;
    for (i = 0; i < stripPtr->stripLen; i++) {
        newStrip->strip[newStrip->stripLen] = stripPtr->strip[i];
        newStrip->stripLen++;
    }
    RwFree(stripPtr->strip);
    stripPtr->strip = NULL;
    next = stripPtr->next;
    RwFreeListFree(RPMESHGLOBAL(triStripListEntryFreeList), stripPtr);
    stripPtr = next;

    while (stripPtr != NULL) {
        /* prefer a strip that starts with the vertex the joined strip ends with */
        tempStrip = stripPtr;
        while (tempStrip != NULL) {
            if (newStrip->strip[newStrip->stripLen - 1] == tempStrip->strip[0]) {
                /* the strip continues from the joined end; an odd length needs one more index to
                 * keep the winding */
                if ((newStrip->stripLen % 2) && maintainWinding) {
                    newStrip->strip[newStrip->stripLen] = tempStrip->strip[0];
                    newStrip->stripLen += 1;
                }
                break;
            }
            tempStrip = tempStrip->next;
        }
        if (tempStrip == NULL) {
            /* else one that starts with the vertex before it */
            tempStrip = stripPtr;
            while (tempStrip != NULL) {
                if (newStrip->strip[newStrip->stripLen - 2] == tempStrip->strip[0]) {
                    if (!(newStrip->stripLen % 2) && maintainWinding) {
                        newStrip->strip[newStrip->stripLen] = tempStrip->strip[0];
                        newStrip->strip[newStrip->stripLen + 1] = tempStrip->strip[0];
                        newStrip->stripLen += 2;
                    } else {
                        newStrip->strip[newStrip->stripLen] = tempStrip->strip[0];
                        newStrip->stripLen += 1;
                    }
                    break;
                }
                tempStrip = tempStrip->next;
            }
        }
        if (tempStrip == NULL) {
            /* else the next one, linked by degenerate triangles */
            tempStrip = stripPtr;
            if (!(newStrip->stripLen % 2) || !maintainWinding) {
                newStrip->strip[newStrip->stripLen] = newStrip->strip[newStrip->stripLen - 1];
                newStrip->strip[newStrip->stripLen + 1] = tempStrip->strip[0];
                newStrip->stripLen += 2;
            } else {
                newStrip->strip[newStrip->stripLen] = newStrip->strip[newStrip->stripLen - 1];
                newStrip->strip[newStrip->stripLen + 1] = tempStrip->strip[0];
                newStrip->strip[newStrip->stripLen + 2] = tempStrip->strip[0];
                newStrip->stripLen += 3;
            }
        }

        for (j = 0; j < tempStrip->stripLen; j++) {
            newStrip->strip[newStrip->stripLen] = tempStrip->strip[j];
            newStrip->stripLen++;
        }
        RwFree(tempStrip->strip);
        tempStrip->strip = NULL;
        if (stripPtr == tempStrip) {
            stripPtr = stripPtr->next;
            RwFreeListFree(RPMESHGLOBAL(triStripListEntryFreeList), tempStrip);
        } else {
            tempStrip2 = stripPtr;
            while (tempStrip2->next != tempStrip) {
                tempStrip2 = tempStrip2->next;
            }
            tempStrip2->next = tempStrip->next;
            RwFreeListFree(RPMESHGLOBAL(triStripListEntryFreeList), tempStrip);
        }
    }
    stripList->head = newStrip;
    newStrip->next = NULL;
    return TRUE;
}

/* Builds triangle strips from a build mesh: one mesh per material, joined into a strip each */
static RpMeshHeader *TriStripMeshGenerate(RpBuildMesh *mesh, RwBool preprocess,
                                          RwBool maintainWinding) {
    RpMeshHeader *result;
    RpBuildMeshTriangle **triPointers;
    RpMesh *meshEl;
    RwUInt32 i;
    RwUInt32 j;
    RwUInt32 numMats;
    RwUInt32 meshSize;
    RpBuildMeshTriangle **tempTriPtr;
    RpBuildMeshTriangle *triList;
    TriStripList stripList;
    TriStripListEntry *stripPtr;
    RwUInt16 numOutMeshes = 0;
    RxVertexIndex *stripMeshInds;
    RpMesh **outMeshes;
    RpMesh *outMeshInfo;
    RwUInt32 totalIndices;
    RpMaterial *lastMat;
    RwUInt32 bytes;
    RwUInt32 indexSize;

    triPointers = RwMalloc(mesh->numTriangles * sizeof(RpBuildMeshTriangle *),
                           rwMEMHINTDUR_FUNCTION | rwID_MESHMODULE);
    if (triPointers == NULL) {
        return NULL;
    }
    for (i = 0; i < mesh->numTriangles; i++) {
        triPointers[i] = &mesh->meshTriangles[i];
    }
    qsort(triPointers, mesh->numTriangles, sizeof(RpBuildMeshTriangle *), SortPolygons);

    /* Count the materials: the sorted triangles group into one run per material */
    numMats = 1;
    if (mesh->numTriangles >= 2) {
        lastMat = triPointers[0]->material;
        for (i = 1; i < mesh->numTriangles; i++) {
            if (triPointers[i]->material != lastMat) {
                lastMat = triPointers[i]->material;
                numMats++;
            }
        }
    }
    outMeshes = RwMalloc(sizeof(RpMesh *) * numMats,
                         rwMEMHINTDUR_FUNCTION | rwID_MESHMODULE | rwMEMHINTFLAG_RESIZABLE);
    outMeshInfo = RwMalloc(sizeof(RpMesh) * numMats, rwMEMHINTDUR_FUNCTION | rwID_MESHMODULE);

    /* Fill in the materials, with each numIndices first the index of the run's first triangle,
     * then its length */
    numMats = 1;
    outMeshInfo[0].material = triPointers[0]->material;
    outMeshInfo[0].numIndices = 0;
    outMeshInfo[0].indices = NULL;
    if (mesh->numTriangles >= 2) {
        for (i = 0; i < mesh->numTriangles - 1; i++) {
            if (triPointers[i]->material != triPointers[i + 1]->material) {
                outMeshInfo[numMats].material = triPointers[i + 1]->material;
                outMeshInfo[numMats].numIndices = i + 1;
                outMeshInfo[numMats].indices = NULL;
                outMeshInfo[numMats - 1].numIndices = (i + 1) - outMeshInfo[numMats - 1].numIndices;
                numMats++;
            }
        }
    }
    outMeshInfo[numMats - 1].numIndices = mesh->numTriangles - outMeshInfo[numMats - 1].numIndices;

    RPMESHGLOBAL(triStripListEntryFreeList) =
        RwFreeListCreate(sizeof(TriStripListEntry), (mesh->numTriangles / 10) + 5, sizeof(RwUInt32),
                         rwMEMHINTDUR_FUNCTION | rwID_MESHMODULE);
    tempTriPtr = triPointers;
    stripList.head = NULL;
    for (i = 0; i < numMats; i++) {
        triList = RwMalloc(sizeof(RpBuildMeshTriangle) * outMeshInfo[i].numIndices,
                           rwMEMHINTDUR_FUNCTION | rwID_MESHMODULE);
        for (j = 0; j < outMeshInfo[i].numIndices; j++) {
            triList[j] = *tempTriPtr[0];
            tempTriPtr++;
        }
        TriStripStripTris(triList, outMeshInfo[i].numIndices, &stripList, preprocess);
        TriStripJoin(&stripList, maintainWinding);

        stripPtr = stripList.head;
        while (stripPtr != NULL) {
            bytes = sizeof(RpMesh) + (sizeof(RxVertexIndex) * stripPtr->stripLen);
            meshEl = RwMalloc(bytes, rwMEMHINTDUR_FUNCTION | rwID_MESHMODULE);
            meshEl->material = outMeshInfo[i].material;
            meshEl->numIndices = stripPtr->stripLen;
            meshEl->indices = (RxVertexIndex *)(meshEl + 1);
            for (j = 0; j < meshEl->numIndices; j++) {
                meshEl->indices[j] = stripPtr->strip[j];
            }
            outMeshes[numOutMeshes] = meshEl;
            numOutMeshes++;
            stripPtr = stripPtr->next;
        }
        while (stripList.head != NULL) {
            stripPtr = stripList.head;
            stripList.head = stripPtr->next;
            RwFree(stripPtr->strip);
            stripPtr->strip = NULL;
            RwFreeListFree(RPMESHGLOBAL(triStripListEntryFreeList), stripPtr);
        }
        RwFree(triList);
    }
    RwFreeListDestroy(RPMESHGLOBAL(triStripListEntryFreeList));
    RPMESHGLOBAL(triStripListEntryFreeList) = NULL;

    meshSize = sizeof(RpMeshHeader);
    totalIndices = 0;
    for (i = 0; i < numOutMeshes; i++) {
        indexSize = sizeof(RxVertexIndex) * outMeshes[i]->numIndices;
        meshSize += sizeof(RpMesh) + indexSize;
        totalIndices += outMeshes[i]->numIndices;
    }
    result = _rpMeshHeaderCreate(meshSize);
    result->flags = rpMESHHEADERTRISTRIP;
    result->numMeshes = numOutMeshes;
    result->serialNum = RPMESHGLOBAL(nextSerialNum);
    result->firstMeshOffset = 0;
    result->totalIndicesInMesh = totalIndices;
    RPMESHGLOBAL(nextSerialNum)++;

    meshEl = (RpMesh *)(result + 1);
    stripMeshInds = (RxVertexIndex *)(meshEl + numOutMeshes);
    for (i = 0; i < numOutMeshes; i++) {
        meshEl->indices = stripMeshInds;
        meshEl->numIndices = outMeshes[i]->numIndices;
        meshEl->material = outMeshes[i]->material;
        memcpy(stripMeshInds, outMeshes[i]->indices,
               sizeof(RxVertexIndex) * outMeshes[i]->numIndices);
        stripMeshInds += meshEl->numIndices;
        meshEl++;
        RwFree(outMeshes[i]);
        outMeshes[i] = NULL;
    }
    RwFree(triPointers);
    RwFree(outMeshes);
    RwFree(outMeshInfo);
    return result;
}

/* The default triangle strip generator */
RpMeshHeader *RpBuildMeshGenerateDefaultTriStrip(RpBuildMesh *buildMesh, void *data) {
    return TriStripMeshGenerate(buildMesh, FALSE, TRUE);
}

/* Builds triangle lists from a build mesh: one mesh per material */
RpMeshHeader *_rpTriListMeshGenerate(RpBuildMesh *buildMesh, void *data) {
    RpBuildMeshTriangle **triPointers;
    RpMeshHeader *result;
    RwUInt32 i;
    RwUInt32 numMats;
    RwUInt32 meshSize;
    RpMesh *meshEl;
    RxVertexIndex *meshTriInds;
    RpMaterial *lastMat;

    triPointers = RwMalloc(buildMesh->numTriangles * sizeof(RpBuildMeshTriangle *),
                           rwMEMHINTDUR_FUNCTION | rwID_MESHMODULE);
    if (triPointers != NULL) {
        for (i = 0; i < buildMesh->numTriangles; i++) {
            triPointers[i] = &buildMesh->meshTriangles[i];
        }
        qsort(triPointers, buildMesh->numTriangles, sizeof(RpBuildMeshTriangle *), SortPolygons);

        numMats = 1;
        if (buildMesh->numTriangles >= 2) {
            lastMat = triPointers[0]->material;
            for (i = 1; i < buildMesh->numTriangles; i++) {
                if (triPointers[i]->material != lastMat) {
                    lastMat = triPointers[i]->material;
                    numMats++;
                }
            }
        }

        meshSize = sizeof(RpMeshHeader) + numMats * sizeof(RpMesh) +
                   buildMesh->numTriangles * (3 * sizeof(RxVertexIndex));
        result = _rpMeshHeaderCreate(meshSize);
        if (result == NULL) {
            RwFree(triPointers);
            RPWORLDERROR((E_RW_NOMEM, meshSize));
            return NULL;
        }
        result->flags = 0;
        result->numMeshes = 1;
        result->serialNum = RPMESHGLOBAL(nextSerialNum);
        result->firstMeshOffset = 0;
        result->totalIndicesInMesh = buildMesh->numTriangles * 3;
        RPMESHGLOBAL(nextSerialNum)++;

        meshEl = (RpMesh *)(result + 1);
        meshTriInds = (RxVertexIndex *)(meshEl + numMats);
        meshEl->numIndices = 0;
        meshEl->material = triPointers[0]->material;
        meshEl->indices = meshTriInds;
        i = 0;
        do {
            if (triPointers[i]->material != meshEl->material) {
                meshEl[1].numIndices = 0;
                meshEl[1].material = triPointers[i]->material;
                meshEl++;
                meshEl->indices = meshTriInds;
                result->numMeshes++;
            }
            i++;
            meshTriInds[0] = triPointers[i - 1]->vertIndex[0];
            meshTriInds[1] = triPointers[i - 1]->vertIndex[1];
            meshTriInds[2] = triPointers[i - 1]->vertIndex[2];
            meshTriInds += 3;
            meshEl->numIndices += 3;
        } while (i < buildMesh->numTriangles);

        _rpMeshHeaderForAllMeshes(result, SortPolygonsInTriListMesh, NULL);
        RwFree(triPointers);
        return result;
    }
    RPWORLDERROR((E_RW_NOMEM, buildMesh->numTriangles * sizeof(RpBuildMeshTriangle *)));
    return NULL;
}

/* The mesh header of a build mesh, as triangle strips or a triangle list; it destroys the build
 * mesh */
RpMeshHeader *_rpMeshOptimise(RpBuildMesh *mesh, RwUInt32 flags) {
    RpTriStripMeshCallBack func;
    void *data;
    RpMeshHeader *newMesh;

    if (mesh != NULL) {
        if (mesh->numTriangles == 0) {
            _rpBuildMeshDestroy(mesh);
            return &MeshopStatic.nullMeshHeader;
        }
        if (flags & rpGEOMETRYTRISTRIP) {
            func = MeshopStatic.meshTristripMethod;
            data = MeshopStatic.data;
        } else {
            func = _rpTriListMeshGenerate;
            data = NULL;
        }
        newMesh = func(mesh, data);
        if (newMesh != NULL) {
            _rpBuildMeshDestroy(mesh);
            return newMesh;
        }
    }
    return NULL;
}
