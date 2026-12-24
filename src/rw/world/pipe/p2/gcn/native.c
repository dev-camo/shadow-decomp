/* RenderWare GameCube native data: reading and writing the instanced data of geometries and world
 * sectors as a stream chunk, with its pointers stored as offsets. */
#include "rw/rpworld.h"
#include <dolphin/gx.h>
#include <dolphin/os.h>
#include <stddef.h>

/* The size of a resource entry's native data chunk: the chunk's header, the platform and the sizes
 * of the two parts of the data, then the parts themselves. The entry's own size has 31 bytes more,
 * for the alignment of the second part.
 * The compiler expanded this function and the next one where they are used. A debug build of
 * another GameCube game with this version of the library has both as functions of their own, with
 * these names and parameters. */
static inline RwUInt32 _rpNativeSize(RwResEntry *resEntry) {
    return rwCHUNKHEADERSIZE + 3 * sizeof(RwInt32) + resEntry->size - 31;
}

/* size_t holds addresses here. It has pointer width on GameCube and ILP32, LP64 and LLP64 hosts. */

/* Turns the offsets of the vertex data and of the display lists back into pointers */
static inline void _rpNativeOffset2Pointer(RpGameCubeInstanceData *vbHeader,
                                           RpGameCubeDisplayList *dList, RwUInt32 numMeshes) {
    RwUInt32 i;
    RwUInt8 *baseAddress = (RwUInt8 *)(((size_t)(dList + numMeshes) + 31) & ~31);

    for (i = 0; i < vbHeader->numVertexDescriptors; i++) {
        vbHeader->vertexDescriptors[i].data =
            baseAddress + (size_t)vbHeader->vertexDescriptors[i].data;
    }
    for (i = 0; i < numMeshes; i++) {
        dList[i].data = baseAddress + (size_t)dList[i].data;
    }
}

/* Reads an object's instanced data from its native data chunk into a new resource entry: the
 * header, then the display lists and the vertex data aligned to 32 bytes, whose offsets are turned
 * back into pointers. Returns the object, or NULL on failure. */
static void *_rpNativeRead(RwStream *stream, void *owner, RwResEntry **resEntryPointer,
                           RwUInt32 numMeshes) {
    RwUInt32 version;
    RwUInt32 size;
    RwUInt32 headerSize;
    RwUInt32 dlistSize;
    RwUInt32 resSize;
    RwPlatformID id;
    RpGameCubeInstanceData *vbHeader;
    RpGameCubeDisplayList *dList;
    RwUInt8 *displayLists;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, &size, &version)) {
        return NULL;
    }
    if (version < rwLIBRARYBASEVERSION || version > RW_STREAM_VERSION) {
        RPWORLDERROR((E_RW_BADVERSION));
        return NULL;
    }
    if (RwStreamReadInt32(stream, (RwInt32 *)&id, sizeof(id)) == NULL) {
        return NULL;
    }
    if (id != rwID_GAMECUBE) {
        return NULL;
    }
    if (RwStreamReadInt32(stream, (RwInt32 *)&headerSize, sizeof(headerSize)) == NULL) {
        return NULL;
    }
    if (RwStreamReadInt32(stream, (RwInt32 *)&dlistSize, sizeof(dlistSize)) == NULL) {
        return NULL;
    }

    resSize = sizeof(RwResEntry) + headerSize + dlistSize + 31;
    *resEntryPointer = RwMalloc(resSize, rwMEMHINTDUR_EVENT | rwID_WORLDPIPEMODULE);
    vbHeader = (RpGameCubeInstanceData *)(*resEntryPointer + 1);
    if (RwStreamRead(stream, vbHeader, headerSize) != headerSize) {
        return NULL;
    }
    displayLists = (RwUInt8 *)(((size_t)vbHeader + headerSize + 31) & ~31);
    if (RwStreamRead(stream, displayLists, dlistSize) != dlistSize) {
        return NULL;
    }

    dList = RPGAMECUBEINSTANCEDISPLAYLISTS(vbHeader);
    _rpNativeOffset2Pointer(vbHeader, dList, numMeshes);

    (*resEntryPointer)->link.next = NULL;
    (*resEntryPointer)->link.prev = NULL;
    (*resEntryPointer)->owner = owner;
    (*resEntryPointer)->size = size;
    (*resEntryPointer)->ownerRef = resEntryPointer;
    (*resEntryPointer)->destroyNotify = _rxGCResEntryWaitDone;
    vbHeader->syncToken = _RwDlTokenCurrent;
    DCFlushRange(*resEntryPointer + 1, (*resEntryPointer)->size);
    GXInvalidateVtxCache();
    return owner;
}

/* Writes a resource entry's instanced data as a native data chunk, with its pointers turned into
 * offsets while it is written */
static RwStream *_rpNativeWrite(RwStream *stream, RwResEntry *resEntry, RwUInt32 numMeshes) {
    RwPlatformID id = rwID_GAMECUBE;
    RwUInt32 chunkSize;
    RwUInt32 headerSize;
    RwUInt32 dListSize;
    RpGameCubeInstanceData *vbHeader = (RpGameCubeInstanceData *)(resEntry + 1);
    RpGameCubeDisplayList *dList = RPGAMECUBEINSTANCEDISPLAYLISTS(vbHeader);
    RwUInt8 *baseAddress;
    RwUInt32 i;

    chunkSize = _rpNativeSize(resEntry) - rwCHUNKHEADERSIZE;
    if (_rwStreamWriteVersionedChunkHeader(stream, rwID_STRUCT, chunkSize, RW_STREAM_VERSION,
                                           RW_STREAM_BUILD) == NULL) {
        return NULL;
    }
    if (RwStreamWriteInt32(stream, (RwInt32 *)&id, sizeof(id)) == NULL) {
        return NULL;
    }
    headerSize = sizeof(RpGameCubeInstanceData) +
                 (vbHeader->numVertexDescriptors - 1) * sizeof(RpGameCubeVertexDescriptor) +
                 numMeshes * sizeof(RpGameCubeDisplayList);
    if (RwStreamWriteInt32(stream, (RwInt32 *)&headerSize, sizeof(headerSize)) == NULL) {
        return NULL;
    }
    dListSize = resEntry->size - headerSize - 31;
    if (RwStreamWriteInt32(stream, (RwInt32 *)&dListSize, sizeof(dListSize)) == NULL) {
        return NULL;
    }

    /* Matching workaround: these loops are the function _rpNativePointer2Offset in the debug build.
     * They are written out here, because with that function the compiler expands _rpNativeWrite in
     * its two callers, which call it (USA (GUPE8P) 0x80465164, 0x80465240). Revisit if another
     * reason for these two calls is found. */
    baseAddress = (RwUInt8 *)(((size_t)(dList + numMeshes) + 31) & ~31);
    for (i = 0; i < vbHeader->numVertexDescriptors; i++) {
        vbHeader->vertexDescriptors[i].data =
            (void *)((size_t)vbHeader->vertexDescriptors[i].data - (size_t)baseAddress);
    }
    for (i = 0; i < numMeshes; i++) {
        dList[i].data = (void *)((size_t)dList[i].data - (size_t)baseAddress);
    }
    if (RwStreamWrite(stream, vbHeader, headerSize) == NULL) {
        return NULL;
    }
    _rpNativeOffset2Pointer(vbHeader, dList, numMeshes);
    if (RwStreamWrite(stream, dList->data, dListSize) == NULL) {
        return NULL;
    }
    DCFlushRange(resEntry + 1, resEntry->size);
    GXInvalidateVtxCache();
    return stream;
}

/* The native data of a geometry: its size, writing and reading */
RwInt32 _rpGeometryNativeSize(const RpGeometry *geometry) {
    if ((geometry->flags & rpGEOMETRYNATIVE) && geometry->repEntry != NULL) {
        return _rpNativeSize(geometry->repEntry);
    }
    return 0;
}

RwStream *_rpGeometryNativeWrite(RwStream *stream, const RpGeometry *geometry) {
    if (geometry->flags & rpGEOMETRYNATIVE) {
        _rpNativeWrite(stream, geometry->repEntry, geometry->mesh->numMeshes);
    }
    return stream;
}

RpGeometry *_rpGeometryNativeRead(RwStream *stream, RpGeometry *geometry) {
    RpGeometry *result =
        _rpNativeRead(stream, geometry, &geometry->repEntry, geometry->mesh->numMeshes);

    return result;
}

/* The native data of a world sector: its size, writing and reading */
RwInt32 _rpWorldSectorNativeSize(const RpWorldSector *sector) {
    if ((RpWorldSectorGetWorld(sector)->flags & rpWORLDNATIVE) && sector->repEntry != NULL) {
        return _rpNativeSize(sector->repEntry);
    }
    return 0;
}

RwStream *_rpWorldSectorNativeWrite(RwStream *stream, const RpWorldSector *sector) {
    RpWorld *world = RpWorldSectorGetWorld(sector);

    if (world->flags & rpWORLDNATIVE) {
        _rpNativeWrite(stream, sector->repEntry, sector->mesh->numMeshes);
    }
    return stream;
}

RpWorldSector *_rpWorldSectorNativeRead(RwStream *stream, RpWorldSector *sector) {
    RpWorldSector *result =
        _rpNativeRead(stream, sector, &sector->repEntry, sector->mesh->numMeshes);

    return result;
}
