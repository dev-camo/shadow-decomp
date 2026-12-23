/* RenderWare GameCube native data: reading and writing the instanced data of geometries and world
 * sectors as a stream chunk, with its pointers stored as offsets. A debug build of another GameCube
 * game with this version of the library has these functions in native.c. */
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
static void *fn_80464A94(RwStream *stream, void *owner, RwResEntry **resEntryPointer,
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

    if (!fn_8047CF50(stream, rwID_STRUCT, &size, &version)) {
        return NULL;
    }
    if (version < rwLIBRARYBASEVERSION || version > RW_STREAM_VERSION) {
        RPWORLDERROR((E_RW_BADVERSION));
        return NULL;
    }
    if (fn_8047D868(stream, &id, sizeof(id)) == NULL) {
        return NULL;
    }
    if (id != rwID_GAMECUBE) {
        return NULL;
    }
    if (fn_8047D868(stream, (RwInt32 *)&headerSize, sizeof(headerSize)) == NULL) {
        return NULL;
    }
    if (fn_8047D868(stream, (RwInt32 *)&dlistSize, sizeof(dlistSize)) == NULL) {
        return NULL;
    }

    resSize = sizeof(RwResEntry) + headerSize + dlistSize + 31;
    *resEntryPointer = RwMalloc(resSize, rwMEMHINTDUR_EVENT | rwID_WORLDPIPEMODULE);
    vbHeader = (RpGameCubeInstanceData *)(*resEntryPointer + 1);
    if (fn_80480D4C(stream, vbHeader, headerSize) != headerSize) {
        return NULL;
    }
    displayLists = (RwUInt8 *)(((size_t)vbHeader + headerSize + 31) & ~31);
    if (fn_80480D4C(stream, displayLists, dlistSize) != dlistSize) {
        return NULL;
    }

    dList = RPGAMECUBEINSTANCEDISPLAYLISTS(vbHeader);
    _rpNativeOffset2Pointer(vbHeader, dList, numMeshes);

    (*resEntryPointer)->link.next = NULL;
    (*resEntryPointer)->link.prev = NULL;
    (*resEntryPointer)->owner = owner;
    (*resEntryPointer)->size = size;
    (*resEntryPointer)->ownerRef = resEntryPointer;
    (*resEntryPointer)->destroyNotify = fn_8046288C;
    vbHeader->syncToken = lbl_805EDF40;
    DCFlushRange(*resEntryPointer + 1, (*resEntryPointer)->size);
    GXInvalidateVtxCache();
    return owner;
}

/* Writes a resource entry's instanced data as a native data chunk, with its pointers turned into
 * offsets while it is written */
static RwStream *fn_80464DAC(RwStream *stream, RwResEntry *resEntry, RwUInt32 numMeshes) {
    RwPlatformID id = rwID_GAMECUBE;
    RwUInt32 chunkSize;
    RwUInt32 headerSize;
    RwUInt32 dListSize;
    RpGameCubeInstanceData *vbHeader = (RpGameCubeInstanceData *)(resEntry + 1);
    RpGameCubeDisplayList *dList = RPGAMECUBEINSTANCEDISPLAYLISTS(vbHeader);
    RwUInt8 *baseAddress;
    RwUInt32 i;

    chunkSize = _rpNativeSize(resEntry) - rwCHUNKHEADERSIZE;
    if (fn_8047CEF0(stream, rwID_STRUCT, chunkSize, RW_STREAM_VERSION, RW_STREAM_BUILD) == NULL) {
        return NULL;
    }
    if (fn_8047D458(stream, &id, sizeof(id)) == NULL) {
        return NULL;
    }
    headerSize = sizeof(RpGameCubeInstanceData) +
                 (vbHeader->numVertexDescriptors - 1) * sizeof(RpGameCubeVertexDescriptor) +
                 numMeshes * sizeof(RpGameCubeDisplayList);
    if (fn_8047D458(stream, (RwInt32 *)&headerSize, sizeof(headerSize)) == NULL) {
        return NULL;
    }
    dListSize = resEntry->size - headerSize - 31;
    if (fn_8047D458(stream, (RwInt32 *)&dListSize, sizeof(dListSize)) == NULL) {
        return NULL;
    }

    /* Matching workaround: these loops are the function _rpNativePointer2Offset in the debug build.
     * They are written out here, because with that function the compiler expands fn_80464DAC in its
     * two callers, which call it (USA (GUPE8P) 0x80465164, 0x80465240). Revisit if another reason
     * for these two calls is found. */
    baseAddress = (RwUInt8 *)(((size_t)(dList + numMeshes) + 31) & ~31);
    for (i = 0; i < vbHeader->numVertexDescriptors; i++) {
        vbHeader->vertexDescriptors[i].data =
            (void *)((size_t)vbHeader->vertexDescriptors[i].data - (size_t)baseAddress);
    }
    for (i = 0; i < numMeshes; i++) {
        dList[i].data = (void *)((size_t)dList[i].data - (size_t)baseAddress);
    }
    if (fn_80480ED0(stream, vbHeader, headerSize) == NULL) {
        return NULL;
    }
    _rpNativeOffset2Pointer(vbHeader, dList, numMeshes);
    if (fn_80480ED0(stream, dList->data, dListSize) == NULL) {
        return NULL;
    }
    DCFlushRange(resEntry + 1, resEntry->size);
    GXInvalidateVtxCache();
    return stream;
}

/* The native data of a geometry: its size, writing and reading */
RwInt32 fn_8046510C(const RpGeometry *geometry) {
    if ((geometry->flags & rpGEOMETRYNATIVE) && geometry->repEntry != NULL) {
        return _rpNativeSize(geometry->repEntry);
    }
    return 0;
}

RwStream *fn_80465138(RwStream *stream, const RpGeometry *geometry) {
    if (geometry->flags & rpGEOMETRYNATIVE) {
        fn_80464DAC(stream, geometry->repEntry, geometry->mesh->numMeshes);
    }
    return stream;
}

RpGeometry *fn_80465180(RwStream *stream, RpGeometry *geometry) {
    RpGeometry *result =
        fn_80464A94(stream, geometry, &geometry->repEntry, geometry->mesh->numMeshes);

    return result;
}

/* The native data of a world sector: its size, writing and reading */
RwInt32 fn_804651AC(const RpWorldSector *sector) {
    if ((fn_8045FEA0((RpWorldSector *)sector)->flags & rpWORLDNATIVE) && sector->repEntry != NULL) {
        return _rpNativeSize(sector->repEntry);
    }
    return 0;
}

RwStream *fn_80465200(RwStream *stream, const RpWorldSector *sector) {
    RpWorld *world = fn_8045FEA0((RpWorldSector *)sector);

    if (world->flags & rpWORLDNATIVE) {
        fn_80464DAC(stream, sector->repEntry, sector->mesh->numMeshes);
    }
    return stream;
}

RpWorldSector *fn_80465260(RwStream *stream, RpWorldSector *sector) {
    RpWorldSector *result = fn_80464A94(stream, sector, &sector->repEntry, sector->mesh->numMeshes);

    return result;
}
