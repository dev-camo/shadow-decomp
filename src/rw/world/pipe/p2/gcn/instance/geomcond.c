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
        RxVertexIndex index = srcIndexList[i];
        RxVertexIndex j;

        if (map[srcIndexList[i]] != -1) {
            index = map[srcIndexList[i]];
        }
        for (j = 0; j < index; j++) {
            if (map[j] != -1) {
                numHoles++;
            }
        }
        dstIndexList[i] = index - numHoles;
    }
}

/* Remaps a mesh's indices into each stream's distinct values */
rwGCNIndexDataRemapped *IndexDataCreateRemapped(RpGameCubeStreamRemap *remaps,
                                                rwGCNIndexData *indices, RwUInt32 numStreams,
                                                RwUInt32 numIndices) {
    RwUInt32 indicesSize = numIndices * sizeof(RxVertexIndex);
    RwUInt32 headerSize = numStreams * sizeof(rwGCNIndexDataRemapped);
    rwGCNIndexDataRemapped *remapped =
        RwMalloc(headerSize + numStreams * indicesSize, rwMEMHINTDUR_EVENT | rwID_WORLDPIPEMODULE);
    RwUInt32 offset;
    RwUInt32 i;

    if (remapped == NULL) {
        return NULL;
    }
    memset(remapped, 0, numStreams * sizeof(rwGCNIndexDataRemapped));
    offset = headerSize;
    for (i = 0; i < numStreams; i++) {
        remapped[i].indices = (RxVertexIndex *)((RwUInt8 *)remapped + offset);
        offset += indicesSize;
    }

    for (i = 0; i < numStreams; i++) {
        IndicesRemap(remapped[i].indices, indices[i].indices, remaps[i].remap, numIndices);
    }
    return remapped;
}

/* Builds each stream's distinct values, in vertex order */
RpGameCubeBuiltStream *VertexDataCreateRemapped(RpGameCubeStreamRemap *remaps,
                                                RpGameCubeStreamSource *streams,
                                                RwUInt32 numStreams, RwUInt32 numVertices) {
    size_t headerSize = numStreams * sizeof(RpGameCubeBuiltStream);
    RwUInt32 size = headerSize;
    RpGameCubeBuiltStream *built;
    RwUInt32 offset;
    RwUInt32 i;

    for (i = 0; i < numStreams; i++) {
        size += remaps[i].numValues * TypeGetSize(streams[i].type);
    }
    built = RwMalloc(size, rwMEMHINTDUR_EVENT | rwID_WORLDPIPEMODULE);
    if (built == NULL) {
        return NULL;
    }
    memset(built, 0, headerSize);

    offset = headerSize;
    for (i = 0; i < numStreams; i++) {
        built[i].data = (RwUInt8 *)built + offset;
        offset += remaps[i].numValues * TypeGetSize(streams[i].type);
    }

    for (i = 0; i < numStreams; i++) {
        RwUInt32 elementSize = TypeGetSize(streams[i].type);
        RwUInt32 j;
        RwUInt8 *source = streams[i].data;
        RwUInt8 *destination = built[i].data;

        for (j = 0; j < numVertices; j++) {
            if (remaps[i].remap[j] == -1) {
                memcpy(destination, source, elementSize);
                destination += elementSize;
            }
            source += elementSize;
        }
        built[i].count = remaps[i].numValues;
    }
    return built;
}

/* Finds the duplicate values of each stream: a vertex duplicates an earlier one when the stream
 * and each stream it depends on have equal values there. Each stream's remap gives the earlier
 * vertex, or -1 for a distinct value. */
RpGameCubeStreamRemap *VertexDataCreateMaps(RpGameCubeStreamSource *streams, RwUInt32 numStreams,
                                            RwUInt32 numVertices) {
    RwUInt32 numEntries = numStreams * numVertices;
    size_t headerSize = numStreams * sizeof(RpGameCubeStreamRemap);
    RpGameCubeStreamRemap *remaps = RwMalloc(headerSize + numEntries * sizeof(RwInt32),
                                             rwMEMHINTDUR_EVENT | rwID_WORLDPIPEMODULE);
    RwUInt32 offset;
    RwUInt32 i;

    if (remaps == NULL) {
        return NULL;
    }
    memset(remaps, 0, headerSize);
    offset = headerSize;
    for (i = 0; i < numEntries; i++) {
        ((RwInt32 *)(remaps + numStreams))[i] = -1;
    }
    for (i = 0; i < numStreams; i++) {
        remaps[i].remap = (RwInt32 *)((RwUInt8 *)remaps + offset);
        offset += numVertices * sizeof(RwInt32);
        remaps[i].numValues = numVertices;
    }

    for (i = 0; i < numStreams; i++) {
        RwUInt32 elementSize = TypeGetSize(streams[i].type);
        RwUInt32 vertex;

        for (vertex = 0; vertex < numVertices; vertex++) {
            RwUInt32 other;

            if (remaps[i].remap[vertex] != -1) {
                continue;
            }
            for (other = vertex; other < numVertices; other++) {
                RwBool equal;
                RwInt32 j;
                RwInt8 dependent;
                RwUInt32 dependentSize;

                if (vertex == other) {
                    continue;
                }
                if (!TypeCheckEqual(streams[i].type,
                                    (RwUInt8 *)streams[i].data + elementSize * vertex,
                                    (RwUInt8 *)streams[i].data + elementSize * other)) {
                    continue;
                }

                /* the vertex is a duplicate only if its dependent streams are equal too */
                equal = TRUE;
                j = 0;
                dependent = streams[i].dependencies[0];
                /* (sic) The size is read before the list end is tested, so it reads
                 * streams[-1] at the end of the list (unused then). Computing it inside the loop makes
                 * VertexDataCreateMaps 0x94 bytes shorter than the original (0x714 against 0x7A8),
                 * so the original order is kept. */
                dependentSize = TypeGetSize(streams[dependent].type);
                while (dependent >= 0) {
                    RpGameCubeStreamSource *dependentStream = &streams[dependent];

                    if (!TypeCheckEqual(dependentStream->type,
                                        (RwUInt8 *)dependentStream->data + dependentSize * vertex,
                                        (RwUInt8 *)dependentStream->data + dependentSize * other)) {
                        equal = FALSE;
                        break;
                    }
                    j++;
                    dependent = streams[i].dependencies[j];
                    dependentSize = TypeGetSize(streams[dependent].type);
                }
                if (equal) {
                    remaps[i].remap[other] = vertex;
                    remaps[i].numValues--;
                }
            }
        }
    }
    return remaps;
}
