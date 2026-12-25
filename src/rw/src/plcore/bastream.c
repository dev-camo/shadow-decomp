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

/* Sets up a stream on an open file */
/* Turns a pointer to constant data into a plain one */
typedef union _rwvoidptr {
    const void *constvoidptr;
    void *voidptr;
} _rwvoidptr;

static RwStream *StreamFileInitialize(RwStream *stream, const void *pData) {
    _rwvoidptr voidptr;

    voidptr.constvoidptr = pData;
    if (RwFtell(voidptr.voidptr) == -1) {
        return NULL;
    }
    stream->Type.file.constfpFile = pData;
    return stream;
}

/* Opens the file with the name pData for a stream; returns NULL when it cannot */
static RwStream *StreamFileNameInitialize(RwStream *stream, RwStreamAccessType accessType,
                                          const void *pData) {
    RwStream *result = NULL;
    void *fp = NULL;
    const RwChar *cpFile = (const RwChar *)pData;

    switch (accessType) {
    case rwSTREAMREAD:
        fp = RwFopen(cpFile, "rb");
        break;
    case rwSTREAMWRITE:
        fp = RwFopen(cpFile, "wb");
        break;
    case rwSTREAMAPPEND:
        fp = RwFopen(cpFile, "ab");
        break;
    default:
        RWERRORCORE((E_RW_BADACCESSTYPE));
        break;
    }
    if (fp != NULL) {
        stream->Type.file.fpFile = fp;
        result = stream;
    } else {
        RWERRORCORE((E_RW_FILEOPEN, cpFile));
    }
    return result;
}

/* Sets up a memory stream to read or append to memory, or to write a new block */
static RwStream *StreamMemoryInitialize(RwStream *stream, RwStreamAccessType accessType,
                                        const void *pData) {
    RwStream *result = NULL;
    const RwMemory *mepMem = (const RwMemory *)pData;

    switch (accessType) {
    case rwSTREAMREAD:
        stream->Type.memory.position = 0;
        stream->Type.memory.nSize = mepMem->length;
        stream->Type.memory.memBlock = mepMem->start;
        result = stream;
        break;
    case rwSTREAMWRITE:
        stream->Type.memory.position = 0;
        stream->Type.memory.nSize = 0;
        stream->Type.memory.memBlock = NULL;
        result = stream;
        break;
    case rwSTREAMAPPEND:
        stream->Type.memory.position = mepMem->length;
        stream->Type.memory.nSize = mepMem->length;
        stream->Type.memory.memBlock = mepMem->start;
        result = stream;
        break;
    default:
        RWERRORCORE((E_RW_BADACCESSTYPE));
        break;
    }
    return result;
}

/* Sets up a stream that the functions of pData, an RwStreamCustom, read and write */
static RwStream *StreamCustomInitialize(RwStream *stream, const void *pData) {
    memcpy(&stream->Type.custom, pData, sizeof(RwStreamCustom));
    return stream;
}

/* Initializes a stream of the type and access type from pData; rwOwned is whether the library
 * allocated it. Returns NULL when it cannot. */
RwStream *_rwStreamInitialize(RwStream *stream, RwBool rwOwned, RwStreamType type,
                              RwStreamAccessType accessType, const void *pData) {
    RwStream *result = NULL;

    if (stream == NULL) {
        return NULL;
    }
    stream->type = type;
    stream->accessType = accessType;
    stream->rwOwned = rwOwned;

    switch (type) {
    case rwSTREAMFILE:
        result = StreamFileInitialize(stream, pData);
        break;
    case rwSTREAMFILENAME:
        result = StreamFileNameInitialize(stream, accessType, pData);
        break;
    case rwSTREAMMEMORY:
        result = StreamMemoryInitialize(stream, accessType, pData);
        break;
    case rwSTREAMCUSTOM:
        result = StreamCustomInitialize(stream, pData);
        break;
    default:
        RWERRORCORE((E_RW_BADSTREAMTYPE));
        break;
    }
    return result;
}

/* Reads up to length bytes into buffer, returning the number read */
RwUInt32 RwStreamRead(RwStream *stream, void *buffer, RwUInt32 length) {
    switch (stream->type) {
    case rwSTREAMFILE:
    case rwSTREAMFILENAME: {
        void *fp = stream->Type.file.fpFile;
        RwUInt32 nBytesRead = RwFread(buffer, 1, length, fp);

        if (nBytesRead != length) {
            if (RwFeof(fp)) {
                RWERRORCORE((E_RW_ENDOFSTREAM));
            } else {
                RWERRORCORE((E_RW_READ));
            }
        }
        return nBytesRead;
    }
    case rwSTREAMMEMORY: {
        RwStreamMemory *smpMem = &stream->Type.memory;

        if (length > smpMem->nSize - smpMem->position) {
            length = smpMem->nSize - smpMem->position;
            RWERRORCORE((E_RW_ENDOFSTREAM));
        }
        memcpy(buffer, &smpMem->memBlock[smpMem->position], length);
        smpMem->position += length;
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
        void *fp = stream->Type.file.fpFile;
        RwUInt32 nBytesWritten = RwFwrite(buffer, 1, length, fp);

        if (nBytesWritten != length) {
            RWERRORCORE((E_RW_WRITE));
            return NULL;
        }
        return stream;
    }
    case rwSTREAMMEMORY: {
        RwStreamMemory *smpMem = &stream->Type.memory;

        if (smpMem->memBlock == NULL) {
            smpMem->memBlock =
                RwMalloc(rwSTREAMSTREAMBLOCKSIZE, rwMEMHINTDUR_EVENT | rwID_STREAMMODULE);
            if (smpMem->memBlock == NULL) {
                RWERRORCORE((E_RW_NOMEM, rwSTREAMSTREAMBLOCKSIZE));
                return NULL;
            }
            smpMem->nSize = rwSTREAMSTREAMBLOCKSIZE;
        }
        if (smpMem->nSize - smpMem->position < length) {
            RwUInt32 nAllocSize = length + smpMem->nSize;
            void *pData;

            if (length < rwSTREAMSTREAMBLOCKSIZE) {
                nAllocSize = smpMem->nSize + rwSTREAMSTREAMBLOCKSIZE;
            }
            pData = RwRealloc(smpMem->memBlock, nAllocSize,
                              rwMEMHINTDUR_EVENT | rwMEMHINTFLAG_RESIZABLE | rwID_STREAMMODULE);
            if (pData == NULL) {
                RWERRORCORE((E_RW_NOMEM, nAllocSize - smpMem->nSize));
                return NULL;
            }
            smpMem->memBlock = pData;
            smpMem->nSize = nAllocSize;
        }
        memcpy(&smpMem->memBlock[smpMem->position], buffer, length);
        smpMem->position += length;
        return stream;
    }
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
        RwStream *retVal;

        if (RwFseek(fp, offset, 1)) {
            if (RwFeof(fp)) {
                RWERRORCORE((E_RW_ENDOFSTREAM));
            }
            retVal = NULL;
        } else {
            retVal = stream;
        }
        return retVal;
    }
    case rwSTREAMMEMORY: {
        RwStreamMemory *smpMem = &stream->Type.memory;

        if (smpMem->position + offset > smpMem->nSize) {
            smpMem->position = smpMem->nSize;
            RWERRORCORE((E_RW_ENDOFSTREAM));
            return NULL;
        }
        smpMem->position += offset;
        return stream;
    }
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
 * given to pData */
RwBool RwStreamClose(RwStream *stream, void *pData) {
    RwBool result;

    switch (stream->type) {
    case rwSTREAMFILE:
        result = TRUE;
        break;
    case rwSTREAMFILENAME:
        result = !RwFclose(stream->Type.file.fpFile);
        break;
    case rwSTREAMMEMORY:
        if (stream->accessType != rwSTREAMREAD && pData != NULL) {
            RwMemory *mepMem = (RwMemory *)pData;

            mepMem->start = stream->Type.memory.memBlock;
            mepMem->length = stream->Type.memory.position;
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

/* Opens a stream: pData is a file, a file name, the RwMemory to read or NULL, or the
 * RwStreamCustom */
RwStream *RwStreamOpen(RwStreamType type, RwStreamAccessType accessType, const void *pData) {
    RwStream *stream =
        RwFreeListAlloc(RWSTREAMGLOBAL(streamFreeList), rwMEMHINTDUR_EVENT | rwID_STREAMMODULE);
    if (_rwStreamInitialize(stream, TRUE, type, accessType, pData) == NULL) {
        RwFreeListFree(RWSTREAMGLOBAL(streamFreeList), stream);
        stream = NULL;
    }
    return stream;
}
