/* RenderWare stream chunks and byte order: reading, writing and finding chunk headers, converting
 * memory between the native and the little-endian stream byte order, and reading and writing
 * converted reals and integers. */
#include "rw/rwcore.h"
#include <string.h>
#include "layout_check.h"

/* The bytes converted at a time when writing */
#define rwSTREAMCONVERTBUFFER 0x100

/* A chunk header as it is stored in a stream */
typedef struct __rwMark {
    /* 0x0 */ RwUInt32 type;
    /* 0x4 */ RwUInt32 length;
    /* 0x8 */ RwUInt32 libraryID; /* the version and build number */
} __rwMark;
CHECK_SIZEOF(__rwMark, 0xC);

/* Whether a chunk of this type holds other chunks */
static RwBool ChunkIsComplex(const RwChunkHeaderInfo *chunkHeaderInfo) {
    RwBool result = FALSE;

    switch (chunkHeaderInfo->type) {
    case rwID_STRUCT:
        result = FALSE;
        break;
    case rwID_STRING:
        result = FALSE;
        break;
    case rwID_EXTENSION:
        result = FALSE;
        break;
    case rwID_CAMERA:
        result = TRUE;
        break;
    case rwID_TEXTURE:
        result = TRUE;
        break;
    case rwID_MATERIAL:
        result = TRUE;
        break;
    case rwID_MATLIST:
        result = TRUE;
        break;
    case rwID_ATOMICSECT:
        result = TRUE;
        break;
    case rwID_PLANESECT:
        result = TRUE;
        break;
    case rwID_WORLD:
        result = TRUE;
        break;
    case rwID_MATRIX:
        result = FALSE;
        break;
    case rwID_FRAMELIST:
        result = TRUE;
        break;
    case rwID_GEOMETRY:
        result = TRUE;
        break;
    case rwID_CLUMP:
        result = TRUE;
        break;
    case rwID_LIGHT:
        result = TRUE;
        break;
    case rwID_UNICODESTRING:
        result = FALSE;
        break;
    case rwID_ATOMIC:
        result = TRUE;
        break;
    case rwID_GEOMETRYLIST:
        result = TRUE;
        break;
    default:
        result = FALSE;
        break;
    }
    return result;
}

RwBool _rwStreamReadChunkHeader(RwStream *stream, RwUInt32 *type, RwUInt32 *length,
                                RwUInt32 *version, RwUInt32 *buildNum) {
    RwBool status;
    __rwMark mark;
    RwChunkHeaderInfo chunkHdrInfo;

    status = RwStreamRead(stream, &mark, sizeof(mark)) == sizeof(mark);
    if (!status) {
        RWERRORCORE((E_RW_READ));
        return FALSE;
    }
    RwMemNative32(&mark, sizeof(mark));

    chunkHdrInfo.type = mark.type;
    chunkHdrInfo.length = mark.length;
    if (!(mark.libraryID & 0xFFFF0000)) {
        /* an old library ID is the version alone */
        chunkHdrInfo.version = mark.libraryID << 8;
        chunkHdrInfo.buildNum = 0;
    } else {
        chunkHdrInfo.version =
            (((mark.libraryID >> 14) & 0x3FF00) + 0x30000) | ((mark.libraryID >> 16) & 0x3F);
        chunkHdrInfo.buildNum = mark.libraryID & 0xFFFF;
    }
    chunkHdrInfo.isComplex = ChunkIsComplex(&chunkHdrInfo);

    if (type != NULL) {
        *type = chunkHdrInfo.type;
    }
    if (length != NULL) {
        *length = chunkHdrInfo.length;
    }
    if (buildNum != NULL) {
        *buildNum = chunkHdrInfo.buildNum;
    }
    if (version != NULL) {
        *version = chunkHdrInfo.version;
    }
    return TRUE;
}

RwStream *_rwStreamWriteVersionedChunkHeader(RwStream *stream, RwInt32 type, RwInt32 size,
                                             RwUInt32 version, RwUInt32 buildNum) {
    __rwMark mark;
    RwStream *streamRet;

    mark.type = type;
    mark.length = size;
    /* the version's 0x3XXYY digits go to the top ten bits, below them its low six bits, and the
     * build number fills the low half */
    mark.libraryID =
        (((version - 0x30000) << 14) & 0xFFC00000) | ((version & 0x3F) << 16) | (buildNum & 0xFFFF);
    RwMemLittleEndian32(&mark, sizeof(mark));
    streamRet = RwStreamWrite(stream, &mark, sizeof(mark));
    return streamRet;
}

/* Finds the next chunk of a type, skipping others; refuses chunks of unsupported versions */
RwInt32 RwStreamFindChunk(RwStream *stream, RwUInt32 type, RwUInt32 *lengthOut,
                          RwUInt32 *versionOut) {
    RwUInt32 readType;
    RwUInt32 readLength;
    RwUInt32 readVersion;

    while (_rwStreamReadChunkHeader(stream, &readType, &readLength, &readVersion, NULL)) {
        if (readType == type) {
            if (readVersion < rwLIBRARYBASEVERSION) {
                RWERRORCORE((E_RW_BADVERSION));
                return FALSE;
            }
            if (readVersion > RW_STREAM_VERSION) {
                RWERRORCORE((E_RW_BADVERSION));
                return FALSE;
            }
            if (lengthOut != NULL) {
                *lengthOut = readLength;
            }
            if (versionOut != NULL) {
                *versionOut = readVersion;
            }
            return TRUE;
        }
        if (RwStreamSkip(stream, readLength) == NULL) {
            return FALSE;
        }
    }
    return FALSE;
}

/* Converts 32-bit words from the native byte order to the stream's little-endian order (the
 * compiler turns the byte swap and the store into stwbrx) */
void *RwMemLittleEndian32(void *mem, RwUInt32 size) {
    RwUInt32 *memInt = mem;

    for (size >>= 2; size > 0; size--) {
        *memInt = (*memInt >> 24) | ((*memInt >> 8) & 0xFF00) | ((*memInt << 8) & 0xFF0000) |
                  (*memInt << 24);
        memInt++;
    }
    return mem;
}

/* Converts 16-bit words from the native byte order to the stream's little-endian order */
void *RwMemLittleEndian16(void *mem, RwUInt32 size) {
    RwUInt16 *memInt = mem;

    for (size >>= 1; size > 0; size--) {
        *memInt = (*memInt >> 8) | (*memInt << 8);
        memInt++;
    }
    return mem;
}

/* Converts 32-bit words from the stream's little-endian order to the native byte order; the
 * same swap as RwMemLittleEndian32 */
void *RwMemNative32(void *mem, RwUInt32 size) {
    RwUInt32 *memInt = mem;

    for (size >>= 2; size > 0; size--) {
        *memInt = (*memInt >> 24) | ((*memInt >> 8) & 0xFF00) | ((*memInt << 8) & 0xFF0000) |
                  (*memInt << 24);
        memInt++;
    }
    return mem;
}

/* Converts 16-bit words from the stream's little-endian order to the native byte order; the
 * same swap as RwMemLittleEndian16 */
void *RwMemNative16(void *mem, RwUInt32 size) {
    RwUInt16 *memInt = mem;

    for (size >>= 1; size > 0; size--) {
        *memInt = (*memInt >> 8) | (*memInt << 8);
        memInt++;
    }
    return mem;
}

RwStream *RwStreamWriteReal(RwStream *stream, const RwReal *reals, RwUInt32 numBytes) {
    RwUInt8 convertBuffer[rwSTREAMCONVERTBUFFER];

    while (numBytes != 0) {
        RwUInt32 bytesToWrite =
            (numBytes < rwSTREAMCONVERTBUFFER) ? numBytes : rwSTREAMCONVERTBUFFER;

        memcpy(convertBuffer, reals, bytesToWrite);
        RwMemLittleEndian32(convertBuffer, bytesToWrite);
        if (RwStreamWrite(stream, convertBuffer, bytesToWrite) == NULL) {
            return NULL;
        }
        numBytes -= bytesToWrite;
        /* on to the next bytes */
        reals = (const RwReal *)((const RwUInt8 *)reals + bytesToWrite);
    }
    return stream;
}

RwStream *RwStreamWriteInt32(RwStream *stream, const RwInt32 *ints, RwUInt32 numBytes) {
    RwUInt8 convertBuffer[rwSTREAMCONVERTBUFFER];

    while (numBytes != 0) {
        RwUInt32 bytesToWrite =
            (numBytes < rwSTREAMCONVERTBUFFER) ? numBytes : rwSTREAMCONVERTBUFFER;

        memcpy(convertBuffer, ints, bytesToWrite);
        RwMemLittleEndian32(convertBuffer, bytesToWrite);
        if (RwStreamWrite(stream, convertBuffer, bytesToWrite) == NULL) {
            return NULL;
        }
        numBytes -= bytesToWrite;
        /* on to the next bytes */
        ints = (const RwInt32 *)((const RwUInt8 *)ints + bytesToWrite);
    }
    return stream;
}

RwStream *RwStreamWriteInt16(RwStream *stream, const RwInt16 *ints, RwUInt32 numBytes) {
    RwUInt8 convertBuffer[rwSTREAMCONVERTBUFFER];

    while (numBytes != 0) {
        RwUInt32 bytesToWrite =
            (numBytes < rwSTREAMCONVERTBUFFER) ? numBytes : rwSTREAMCONVERTBUFFER;

        memcpy(convertBuffer, ints, bytesToWrite);
        RwMemLittleEndian16(convertBuffer, bytesToWrite);
        if (RwStreamWrite(stream, convertBuffer, bytesToWrite) == NULL) {
            return NULL;
        }
        numBytes -= bytesToWrite;
        /* on to the next bytes */
        ints = (const RwInt16 *)((const RwUInt8 *)ints + bytesToWrite);
    }
    return stream;
}

RwStream *RwStreamReadInt16(RwStream *stream, RwInt16 *ints, RwUInt32 numBytes) {
    if (RwStreamRead(stream, ints, numBytes) == 0) {
        RWERRORCORE((E_RW_READ));
        return NULL;
    }
    RwMemNative16(ints, numBytes);
    return stream;
}

RwStream *RwStreamReadReal(RwStream *stream, RwReal *reals, RwUInt32 numBytes) {
    if (RwStreamRead(stream, reals, numBytes) == 0) {
        RWERRORCORE((E_RW_READ));
        return NULL;
    }
    RwMemNative32(reals, numBytes);
    return stream;
}

RwStream *RwStreamReadInt32(RwStream *stream, RwInt32 *ints, RwUInt32 numBytes) {
    if (RwStreamRead(stream, ints, numBytes) == 0) {
        RWERRORCORE((E_RW_READ));
        return NULL;
    }
    RwMemNative32(ints, numBytes);
    return stream;
}

RwStream *RwStreamReadChunkHeaderInfo(RwStream *stream, RwChunkHeaderInfo *chunkHeaderInfo) {
    RwUInt32 readType;
    RwUInt32 readLength;
    RwUInt32 readVersion;
    RwUInt32 readBuildNum;

    if (!_rwStreamReadChunkHeader(stream, &readType, &readLength, &readVersion, &readBuildNum)) {
        return NULL;
    }
    chunkHeaderInfo->type = readType;
    chunkHeaderInfo->length = readLength;
    chunkHeaderInfo->version = readVersion;
    chunkHeaderInfo->buildNum = readBuildNum;
    chunkHeaderInfo->isComplex = ChunkIsComplex(chunkHeaderInfo);
    return stream;
}
