/* RenderWare GameCube instancing: finding the duplicate values of vertex streams, building each
 * stream's distinct values and remapping mesh indices into them. */
#include "rw/rpworld.h"
#include <string.h>

/* The size of an element of the type */
static inline RwUInt32 TypeGetSize(rwDataType type) {
    switch (type) {
    case rwDATATYPE_INT8:
        return 1;
    case rwDATATYPE_INT16:
        return 2;
    case rwDATATYPE_INT24:
        return 3;
    case rwDATATYPE_INT32:
        return 4;
    case rwDATATYPE_REAL:
        return 4;
    case rwDATATYPE_V2D:
        return 8;
    case rwDATATYPE_V3D:
        return 12;
    case rwDATATYPE_V4D:
        return 16;
    case rwDATATYPE_RGBA:
        return 4;
    default:
        return 0;
    }
}

/* Whether two elements of the type are equal */
static inline RwBool TypeCheckEqual(rwDataType type, void *a, void *b) {
    switch (type) {
    case rwDATATYPE_INT8:
        return *(RwUInt8 *)a == *(RwUInt8 *)b;
    case rwDATATYPE_INT16:
        return *(RwUInt16 *)a == *(RwUInt16 *)b;
    case rwDATATYPE_INT24:
        return ((RwUInt8 *)a)[0] == ((RwUInt8 *)b)[0] && ((RwUInt8 *)a)[1] == ((RwUInt8 *)b)[1] &&
               ((RwUInt8 *)a)[2] == ((RwUInt8 *)b)[2];
    case rwDATATYPE_INT32:
        return *(RwUInt32 *)a == *(RwUInt32 *)b;
    case rwDATATYPE_REAL:
        return *(RwUInt32 *)a == *(RwUInt32 *)b;
    case rwDATATYPE_V2D:
        return ((RwUInt32 *)a)[0] == ((RwUInt32 *)b)[0] && ((RwUInt32 *)a)[1] == ((RwUInt32 *)b)[1];
    case rwDATATYPE_V3D:
        return ((RwUInt32 *)a)[0] == ((RwUInt32 *)b)[0] &&
               ((RwUInt32 *)a)[1] == ((RwUInt32 *)b)[1] && ((RwUInt32 *)a)[2] == ((RwUInt32 *)b)[2];
    case rwDATATYPE_V4D:
        return ((RwUInt32 *)a)[0] == ((RwUInt32 *)b)[0] &&
               ((RwUInt32 *)a)[1] == ((RwUInt32 *)b)[1] &&
               ((RwUInt32 *)a)[2] == ((RwUInt32 *)b)[2] && ((RwUInt32 *)a)[3] == ((RwUInt32 *)b)[3];
    case rwDATATYPE_RGBA:
        return *(RwUInt32 *)a == *(RwUInt32 *)b;
    default:
        return FALSE;
    }
}

/* Remaps mesh indices into a stream's distinct values: an index is replaced by the earlier vertex it
 * duplicates, less the duplicates before that vertex.
 * The compiler expanded this function in IndexDataCreateRemapped. A debug build of another GameCube
 * game with this version of the library has it as a function of its own, with this name, these
 * parameters and these variables. */
static inline void IndicesRemap(RxVertexIndex *dstIndexList, RxVertexIndex *srcIndexList,
                                RwInt32 *map, RwUInt32 numIndices) {
    RwUInt32 i;

    for (i = 0; i < numIndices; i++) {
        RwInt32 numHoles = 0;
        RxVertexIndex j = srcIndexList[i];
        RxVertexIndex index;

        if (map[srcIndexList[i]] != -1) {
            j = map[srcIndexList[i]];
        }
        for (index = 0; index < j; index++) {
            if (map[index] != -1) {
                numHoles++;
            }
        }
        dstIndexList[i] = j - numHoles;
    }
}

/* Remaps a mesh's indices into each stream's distinct values */
rwGCNIndexDataRemapped *IndexDataCreateRemapped(rwGCNVtxDataMap *vtxDataMap,
                                                rwGCNIndexData *indexData, RwUInt32 numEntries,
                                                RwUInt32 numIndices) {
    RwUInt32 size = numIndices * sizeof(RxVertexIndex);
    RwUInt32 headerSize = numEntries * sizeof(rwGCNIndexDataRemapped);
    rwGCNIndexDataRemapped *indexDataRemapped =
        RwMalloc(headerSize + numEntries * size, rwMEMHINTDUR_EVENT | rwID_WORLDPIPEMODULE);
    RwUInt32 offset;
    RwUInt32 i;

    if (indexDataRemapped == NULL) {
        return NULL;
    }
    memset(indexDataRemapped, 0, numEntries * sizeof(rwGCNIndexDataRemapped));
    offset = headerSize;
    for (i = 0; i < numEntries; i++) {
        indexDataRemapped[i].indices = (RxVertexIndex *)((RwUInt8 *)indexDataRemapped + offset);
        offset += size;
    }

    for (i = 0; i < numEntries; i++) {
        IndicesRemap(indexDataRemapped[i].indices, indexData[i].indices, vtxDataMap[i].map,
                     numIndices);
    }
    return indexDataRemapped;
}

/* Builds each stream's distinct values, in vertex order */
rwGCNVtxDataRemapped *VertexDataCreateRemapped(rwGCNVtxDataMap *vtxDataMap, rwGCNVtxData *vtxData,
                                               RwUInt32 numEntries, RwUInt32 numVerts) {
    size_t headerSize = numEntries * sizeof(rwGCNVtxDataRemapped);
    RwUInt32 size = headerSize;
    rwGCNVtxDataRemapped *vtxDataRemapped;
    RwUInt32 offset;
    RwUInt32 i;

    for (i = 0; i < numEntries; i++) {
        size += vtxDataMap[i].num * TypeGetSize(vtxData[i].type);
    }
    vtxDataRemapped = RwMalloc(size, rwMEMHINTDUR_EVENT | rwID_WORLDPIPEMODULE);
    if (vtxDataRemapped == NULL) {
        return NULL;
    }
    memset(vtxDataRemapped, 0, headerSize);

    offset = headerSize;
    for (i = 0; i < numEntries; i++) {
        vtxDataRemapped[i].data = (RwUInt8 *)vtxDataRemapped + offset;
        offset += vtxDataMap[i].num * TypeGetSize(vtxData[i].type);
    }

    for (i = 0; i < numEntries; i++) {
        RwUInt32 elementSize = TypeGetSize(vtxData[i].type);
        RwUInt32 j;
        RwUInt8 *srcData = vtxData[i].data;
        RwUInt8 *dstData = vtxDataRemapped[i].data;

        for (j = 0; j < numVerts; j++) {
            if (vtxDataMap[i].map[j] == -1) {
                memcpy(dstData, srcData, elementSize);
                dstData += elementSize;
            }
            srcData += elementSize;
        }
        vtxDataRemapped[i].num = vtxDataMap[i].num;
    }
    return vtxDataRemapped;
}

/* Finds the duplicate values of each stream: a vertex duplicates an earlier one when the stream
 * and each stream it depends on have equal values there. Each stream's remap gives the earlier
 * vertex, or -1 for a distinct value. */
rwGCNVtxDataMap *VertexDataCreateMaps(rwGCNVtxData *vtxData, RwUInt32 numEntries,
                                      RwUInt32 numVerts) {
    RwUInt32 count = numEntries * numVerts;
    size_t headerSize = numEntries * sizeof(rwGCNVtxDataMap);
    rwGCNVtxDataMap *vtxDataMap =
        RwMalloc(headerSize + count * sizeof(RwInt32), rwMEMHINTDUR_EVENT | rwID_WORLDPIPEMODULE);
    RwUInt32 offset;
    RwUInt32 i;

    if (vtxDataMap == NULL) {
        return NULL;
    }
    memset(vtxDataMap, 0, headerSize);
    offset = headerSize;
    for (i = 0; i < count; i++) {
        ((RwInt32 *)(vtxDataMap + numEntries))[i] = -1;
    }
    for (i = 0; i < numEntries; i++) {
        vtxDataMap[i].map = (RwInt32 *)((RwUInt8 *)vtxDataMap + offset);
        offset += numVerts * sizeof(RwInt32);
        vtxDataMap[i].num = numVerts;
    }

    for (i = 0; i < numEntries; i++) {
        RwUInt32 size = TypeGetSize(vtxData[i].type);
        RwUInt32 j;

        for (j = 0; j < numVerts; j++) {
            RwUInt32 k;

            if (vtxDataMap[i].map[j] != -1) {
                continue;
            }
            for (k = j; k < numVerts; k++) {
                RwBool equal;
                RwInt32 dep;
                RwInt8 depIndex;
                RwUInt32 depSize;

                if (j == k) {
                    continue;
                }
                if (!TypeCheckEqual(vtxData[i].type, (RwUInt8 *)vtxData[i].data + size * j,
                                    (RwUInt8 *)vtxData[i].data + size * k)) {
                    continue;
                }

                /* the vertex is a duplicate only if its dependent streams are equal too */
                equal = TRUE;
                dep = 0;
                depIndex = vtxData[i].dep[0];
                /* (sic) The size is read before the list end is tested, so it reads vtxData[-1] at
                 * the end of the list (unused then). Computing it inside the loop makes
                 * VertexDataCreateMaps 0x94 bytes shorter than the original (0x714 against 0x7A8),
                 * so the original order is kept. */
                depSize = TypeGetSize(vtxData[depIndex].type);
                while (depIndex >= 0) {
                    rwGCNVtxData *dependentStream = &vtxData[depIndex];

                    if (!TypeCheckEqual(dependentStream->type,
                                        (RwUInt8 *)dependentStream->data + depSize * j,
                                        (RwUInt8 *)dependentStream->data + depSize * k)) {
                        equal = FALSE;
                        break;
                    }
                    dep++;
                    depIndex = vtxData[i].dep[dep];
                    depSize = TypeGetSize(vtxData[depIndex].type);
                }
                if (equal) {
                    vtxDataMap[i].map[k] = j;
                    vtxDataMap[i].num--;
                }
            }
        }
    }
    return vtxDataMap;
}
