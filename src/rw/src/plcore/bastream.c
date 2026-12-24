/* RenderWare streams: reading, writing and skipping through files, memory and custom functions. */
#include "rw/rwcore.h"
#include <string.h>
#include "layout_check.h"

/* The size a memory stream's block starts at and grows by at least */
#define rwSTREAMSTREAMBLOCKSIZE 512

#define RWSTREAMGLOBAL(var)                                                                        \
    (RWPLUGINOFFSET(rwStreamGlobals, RwEngineInstance, streamModule.globalsOffset)->var)

/* The engine globals of the stream module */
typedef struct rwStreamGlobals {
    /* 0x0 */ RwFreeList *streamFreeList;
} rwStreamGlobals;
CHECK_SIZEOF(rwStreamGlobals, 0x4);

static RwFreeList _rwStreamFreeList;

static RwInt32 _rwStreamFreeListBlockSize = 16;     /* streams per free list block */
static RwInt32 _rwStreamFreeListPreallocBlocks = 1; /* free list blocks to preallocate */

static RwModuleInfo streamModule;

void *_rwStreamModuleOpen(void *instance, RwInt32 offset, RwInt32 size) {
    streamModule.globalsOffset = offset;
    RWSTREAMGLOBAL(streamFreeList) = RwFreeListCreateAndPreallocateSpace(
        sizeof(RwStream), _rwStreamFreeListBlockSize, 4, _rwStreamFreeListPreallocBlocks,
        &_rwStreamFreeList, rwMEMHINTDUR_GLOBAL | rwID_STREAMMODULE);
    if (RWSTREAMGLOBAL(streamFreeList) == NULL) {
        return NULL;
    }
    streamModule.numInstances++;
    return instance;
}

void *_rwStreamModuleClose(void *instance, RwInt32 offset, RwInt32 size) {
    if (RWSTREAMGLOBAL(streamFreeList) != NULL) {
        RwFreeListDestroy(RWSTREAMGLOBAL(streamFreeList));
    }
    streamModule.numInstances--;
    return instance;
}

/* Reads up to length bytes into buffer, returning the number read */
RwUInt32 RwStreamRead(RwStream *stream, void *buffer, RwUInt32 length) {
    switch (stream->type) {
    case rwSTREAMFILE:
    case rwSTREAMFILENAME: {
        void *fp = stream->Type.file.fpFile;
        RwUInt32 bytesRead = RwFread(buffer, 1, length, fp);

        if (bytesRead != length) {
            if (RwFeof(fp)) {
                RWERRORCORE((E_RW_ENDOFSTREAM));
            } else {
                RWERRORCORE((E_RW_READ));
            }
        }
        return bytesRead;
    }
    case rwSTREAMMEMORY: {
        RwUInt32 available = stream->Type.memory.nSize - stream->Type.memory.position;

        if (length > available) {
            length = available;
            RWERRORCORE((E_RW_ENDOFSTREAM));
        }
        memcpy(buffer, stream->Type.memory.memBlock + stream->Type.memory.position, length);
        stream->Type.memory.position += length;
        return length;
    }
    case rwSTREAMCUSTOM:
        return stream->Type.custom.sfnread(stream->Type.custom.data, buffer, length);
    default:
        RWERRORCORE((E_RW_BADSTREAMTYPE));
        return 0;
    }
}

/* Writes length bytes from buffer; a memory stream's block grows to fit */
RwStream *RwStreamWrite(RwStream *stream, const void *buffer, RwUInt32 length) {
    switch (stream->type) {
    case rwSTREAMFILE:
    case rwSTREAMFILENAME: {
        RwUInt32 bytesWritten = RwFwrite(buffer, 1, length, stream->Type.file.fpFile);

        if (bytesWritten != length) {
            RWERRORCORE((E_RW_WRITE));
            return NULL;
        }
        return stream;
    }
    case rwSTREAMMEMORY:
        if (stream->Type.memory.memBlock == NULL) {
            stream->Type.memory.memBlock =
                RwMalloc(rwSTREAMSTREAMBLOCKSIZE, rwMEMHINTDUR_EVENT | rwID_STREAMMODULE);
            if (stream->Type.memory.memBlock == NULL) {
                RWERRORCORE((E_RW_NOMEM, rwSTREAMSTREAMBLOCKSIZE));
                return NULL;
            }
            stream->Type.memory.nSize = rwSTREAMSTREAMBLOCKSIZE;
        }
        if (stream->Type.memory.nSize - stream->Type.memory.position < length) {
            RwUInt32 newSize = length + stream->Type.memory.nSize;
            RwUInt8 *memBlock;

            if (length < rwSTREAMSTREAMBLOCKSIZE) {
                newSize = stream->Type.memory.nSize + rwSTREAMSTREAMBLOCKSIZE;
            }
            memBlock = RwRealloc(stream->Type.memory.memBlock, newSize,
                                 rwMEMHINTDUR_EVENT | rwMEMHINTFLAG_RESIZABLE | rwID_STREAMMODULE);
            if (memBlock == NULL) {
                RWERRORCORE((E_RW_NOMEM, newSize - stream->Type.memory.nSize));
                return NULL;
            }
            stream->Type.memory.memBlock = memBlock;
            stream->Type.memory.nSize = newSize;
        }
        memcpy(stream->Type.memory.memBlock + stream->Type.memory.position, buffer, length);
        stream->Type.memory.position += length;
        return stream;
    case rwSTREAMCUSTOM:
        if (stream->Type.custom.sfnwrite(stream->Type.custom.data, buffer, length)) {
            return stream;
        }
        return NULL;
    default:
        RWERRORCORE((E_RW_BADSTREAMTYPE));
        return NULL;
    }
}

/* Skips offset bytes */
RwStream *RwStreamSkip(RwStream *stream, RwUInt32 offset) {
    if (offset == 0) {
        return stream;
    }

    switch (stream->type) {
    case rwSTREAMFILE:
    case rwSTREAMFILENAME: {
        void *fp = stream->Type.file.fpFile;

        if (RwFseek(fp, offset, 1)) {
            if (RwFeof(fp)) {
                RWERRORCORE((E_RW_ENDOFSTREAM));
            }
            return NULL;
        }
        return stream;
    }
    case rwSTREAMMEMORY:
        if (stream->Type.memory.position + offset > stream->Type.memory.nSize) {
            stream->Type.memory.position = stream->Type.memory.nSize;
            RWERRORCORE((E_RW_ENDOFSTREAM));
            return NULL;
        }
        stream->Type.memory.position += offset;
        return stream;
    case rwSTREAMCUSTOM:
        if (stream->Type.custom.sfnskip(stream->Type.custom.data, offset)) {
            return stream;
        }
        return NULL;
    default:
        RWERRORCORE((E_RW_BADSTREAMTYPE));
        return NULL;
    }
}

/* Closes a stream: a file name stream's file is closed, and a written memory stream's block is
 * given to data */
RwBool RwStreamClose(RwStream *stream, void *data) {
    RwBool result;

    switch (stream->type) {
    case rwSTREAMFILE:
        result = TRUE;
        break;
    case rwSTREAMFILENAME:
        result = !RwFclose(stream->Type.file.fpFile);
        break;
    case rwSTREAMMEMORY:
        if (stream->accessType != rwSTREAMREAD && data != NULL) {
            RwMemory *memory = (RwMemory *)data;

            memory->start = stream->Type.memory.memBlock;
            memory->length = stream->Type.memory.position;
        }
        result = TRUE;
        break;
    case rwSTREAMCUSTOM:
        if (stream->Type.custom.sfnclose != NULL) {
            stream->Type.custom.sfnclose(stream->Type.custom.data);
        }
        result = TRUE;
        break;
    default:
        RWERRORCORE((E_RW_BADSTREAMTYPE));
        return FALSE;
    }

    if (stream->rwOwned) {
        RwFreeListFree(RWSTREAMGLOBAL(streamFreeList), stream);
    }
    return result;
}

/* Sets up a memory stream to read or append to memory, or to write a new block */
static inline RwStream *StreamMemoryInitialize(RwStream *stream, RwStreamAccessType accessType,
                                               const RwMemory *memory) {
    RwStream *result = NULL;

    switch (accessType) {
    case rwSTREAMREAD:
        stream->Type.memory.position = 0;
        stream->Type.memory.nSize = memory->length;
        stream->Type.memory.memBlock = memory->start;
        result = stream;
        break;
    case rwSTREAMWRITE:
        stream->Type.memory.position = 0;
        stream->Type.memory.nSize = 0;
        stream->Type.memory.memBlock = NULL;
        result = stream;
        break;
    case rwSTREAMAPPEND:
        stream->Type.memory.position = memory->length;
        stream->Type.memory.nSize = memory->length;
        stream->Type.memory.memBlock = memory->start;
        result = stream;
        break;
    default:
        RWERRORCORE((E_RW_BADACCESSTYPE));
        break;
    }
    return result;
}

/* Initializes a stream of the type and access type from data; returns NULL when it
 * cannot */
static inline RwStream *_rwStreamInitialize(RwStream *stream, RwStreamType type,
                                            RwStreamAccessType accessType, const void *data) {
    RwStream *result = NULL;

    if (stream == NULL) {
        return NULL;
    }
    stream->type = type;
    stream->accessType = accessType;
    stream->rwOwned = TRUE;

    switch (type) {
    case rwSTREAMFILE:
        if (RwFtell((void *)data) == -1) {
            result = NULL;
        } else {
            stream->Type.file.constfpFile = data;
            result = stream;
        }
        break;
    case rwSTREAMFILENAME: {
        void *fp = NULL;

        switch (accessType) {
        case rwSTREAMREAD:
            fp = RwFopen(data, "rb");
            break;
        case rwSTREAMWRITE:
            fp = RwFopen(data, "wb");
            break;
        case rwSTREAMAPPEND:
            fp = RwFopen(data, "ab");
            break;
        default:
            RWERRORCORE((E_RW_BADACCESSTYPE));
            break;
        }
        if (fp != NULL) {
            stream->Type.file.fpFile = fp;
            result = stream;
        } else {
            RWERRORCORE((E_RW_FILEOPEN, data));
        }
        break;
    }
    case rwSTREAMMEMORY:
        result = StreamMemoryInitialize(stream, accessType, (const RwMemory *)data);
        break;
    case rwSTREAMCUSTOM:
        memcpy(&stream->Type.custom, data, sizeof(RwStreamCustom));
        result = stream;
        break;
    default:
        RWERRORCORE((E_RW_BADSTREAMTYPE));
        break;
    }
    return result;
}

/* Opens a stream: data is a file, a file name, the RwMemory to read or NULL, or the
 * RwStreamCustom */
RwStream *RwStreamOpen(RwStreamType type, RwStreamAccessType accessType, const void *data) {
    RwStream *stream =
        RwFreeListAlloc(RWSTREAMGLOBAL(streamFreeList), rwMEMHINTDUR_EVENT | rwID_STREAMMODULE);
    if (_rwStreamInitialize(stream, type, accessType, data) == NULL) {
        RwFreeListFree(RWSTREAMGLOBAL(streamFreeList), stream);
        stream = NULL;
    }
    return stream;
}
