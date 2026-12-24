/* RenderWare file system on the GameCube disc: opening, reading, seeking and polling files through
 * the DVD library, and creating the file system. The original file name is unknown. */
#include "rw/rtgcnfs.h"
#include <dolphin/os.h>
#include <stddef.h>
#include <string.h>

/* The longest path the device is opened with, its prefix included */
#define rtGCNFSMAXPATH 0x100

/* Rounds a length up to whole 32-byte blocks (macro and name inferred). The mask is unsigned: for
 * the 64-bit file length in fn_8047AC10 its high half is 0 and not -1, which decides the registers
 * from USA (GUPE8P) 0x8047AE08 on. */
#define rtGCNFSBLOCKALIGN(length) (((length) + 31) & ~31u)

/* The device state (RTGCNFS_ERROR_*).
 *
 * Matching workaround: the state is declared volatile. After each store fn_8047B154 loads it back
 * as the error callback's argument (USA: the store at 0x8047B1A4 and the load at 0x8047B1AC), and
 * the compiler emits that reload only for a volatile object; as a plain global it passes the
 * stored constant and fn_8047B154 differs in 20 words. Nothing is known to write the state
 * asynchronously (the DVD callback fn_8047A970 does not touch it), so the qualifier is taken as the
 * original declaration of a device status global, not as a threading need. Revisit when the
 * original declaration is found. */
volatile RwInt32 lbl_805EDE90 = RTGCNFS_ERROR_NONE;

/* Tells the file system's error callback of a device state. Matching workaround: an inferred
 * function, which the compiler expanded everywhere. fn_8047B154 reads the state before it tests the
 * callback, as it does for the argument of a call; with its calls written out it differs by 15
 * words. Revisit if a build turns up that has it as code of its own. */
static void GCNFSError(RtFileSystem *fileSystem, RwInt32 error) {
    RtGCNFileSystem *gcnFileSystem = (RtGCNFileSystem *)fileSystem;

    if (gcnFileSystem->errorCallBack != NULL) {
        gcnFileSystem->errorCallBack(error, gcnFileSystem->errorCallBackData);
    }
}

RtFile *fn_8047A7C8(RtFileSystem *fileSystem, RwUInt32 index) {
    if (index < (RwUInt32)fileSystem->maxNbOpenFiles) {
        return &((RtGCNFileSystem *)fileSystem)->files[index].file;
    }
    return NULL;
}

RwChar *fn_8047A7EC(RtFileSystem *fileSystem) {
    return "";
}

void fn_8047A7F4(RtFileSystem *fileSystem) {
    RwFree(((RtGCNFileSystem *)fileSystem)->files);
}

RtFileSystemError fn_8047A824(RtFileSystem *fileSystem, RtFile *file, const RwChar *name,
                              RwUInt32 mode) {
    RtGCNFile *gcnFile = (RtGCNFile *)file;
    RwChar path[rtGCNFSMAXPATH];
    const RwChar *devicePath;

    if (mode & (RTFILE_ACCESS_OPEN_WRITE | RTFILE_ACCESS_OPEN_CREATE | RTFILE_ACCESS_OPEN_APPEND)) {
        return RTFS_ERROR_WRITEPROTECTED;
    }
    devicePath = _rtGetFileNameFromDeviceName(name);
    if (_rtFSBuildFileName(path, rtGCNFSMAXPATH, fileSystem->fsGetDeviceName(fileSystem),
                           devicePath, '/') == NULL) {
        return RTFS_ERROR_FILENAMETOOLONG;
    }
    if (!DVDOpen(path, &gcnFile->fileInfo)) {
        return RTFS_ERROR_FILENOTFOUND;
    }
    file->status = RTFILE_STATUS_READY;
    file->error = RTFILE_ERROR_NOERROR;
    file->position.supportValue = 0;
    gcnFile->cacheValid = FALSE;
    gcnFile->cacheOffset = 0;
    file->length.supportValue = gcnFile->fileInfo.length;
    if (mode & RTFILE_ACCESS_OPEN_ASYNC) {
        file->isAsync = TRUE;
        file->status = RTFILE_STATUS_BUSY;
    } else {
        file->isAsync = FALSE;
        file->status = RTFILE_STATUS_READY;
    }
    file->priority = 2;
    return RTFS_ERROR_NOERROR;
}

void fn_8047A938(RtFile *file) {
    DVDClose(&((RtGCNFile *)file)->fileInfo);
    file->status = RTFILE_STATUS_CLOSED;
}

void fn_8047A970(s32 result, DVDFileInfo *fileInfo) {
    fileInfo->cb.userData = (void *)result;
}

/* Records the drive state while recovering from an error: busy sets the busy error state,
 * anything else clears it. Returns FALSE while the drive is busy. Matching workaround: an inferred
 * function, which the compiler expanded in both callers. fn_8047A978 calls it only when the drive
 * is busy, and its code still has the test; written out in fn_8047B154, the code differs by 62
 * words. Revisit if a build turns up that has it as code of its own. */
static RwBool GCNFSUpdateDriveState(RtFileSystem *fileSystem, RwInt32 driveStatus) {
    if (driveStatus == DVD_STATE_BUSY) {
        fileSystem->status = RTFS_STATUS_NOTREADY;
        lbl_805EDE90 = RTGCNFS_ERROR_BUSY;
        return FALSE;
    }
    fileSystem->status = RTFS_STATUS_READY;
    lbl_805EDE90 = RTGCNFS_ERROR_NONE;
    return TRUE;
}

/* Reads whole 32-byte blocks from the device; an asynchronous read returns at once, and a
 * synchronous one waits, reporting device errors as it does */
RwInt32 fn_8047A978(RtGCNFile *file, void *buffer, RwInt32 length, RwInt32 offset, RwBool async) {
    RtFileSystem *fileSystem = file->file.fileSystem;
    RwInt32 alignedLength = rtGCNFSBLOCKALIGN(length);
    RwInt32 driveStatus;

    BOOL started = DVDReadAsyncPrio(&file->fileInfo, buffer, alignedLength, offset, fn_8047A970,
                                    file->file.priority);

    /* the file's own mode decides; the async argument is not read */
    if (file->file.isAsync) {
        if (started) {
            file->file.status = RTFILE_STATUS_BUSY;
            lbl_805EDE90 = RTGCNFS_ERROR_NONE;
            return alignedLength;
        }
        return 0;
    }

    do {
        OSYieldThread();
        driveStatus = DVDGetDriveStatus();
        switch (driveStatus) {
        case DVD_STATE_FATAL_ERROR:
            file->file.status = RTFILE_STATUS_ERROR;
            fileSystem->status = RTFS_STATUS_FATAL;
            lbl_805EDE90 = RTGCNFS_ERROR_FATAL;
            GCNFSError(fileSystem, RTGCNFS_ERROR_FATAL);
            break;
        case DVD_STATE_NO_DISK:
            file->file.status = RTFILE_STATUS_ERROR;
            fileSystem->status = RTFS_STATUS_NOMEDIA;
            lbl_805EDE90 = RTGCNFS_ERROR_NODISK;
            GCNFSError(fileSystem, RTGCNFS_ERROR_NODISK);
            break;
        case DVD_STATE_COVER_OPEN:
            file->file.status = RTFILE_STATUS_ERROR;
            fileSystem->status = RTFS_STATUS_DOOROPEN;
            lbl_805EDE90 = RTGCNFS_ERROR_COVEROPEN;
            GCNFSError(fileSystem, RTGCNFS_ERROR_COVEROPEN);
            break;
        case DVD_STATE_WRONG_DISK:
            file->file.status = RTFILE_STATUS_ERROR;
            fileSystem->status = RTFS_STATUS_WRONGMEDIA;
            lbl_805EDE90 = RTGCNFS_ERROR_WRONGDISK;
            GCNFSError(fileSystem, RTGCNFS_ERROR_WRONGDISK);
            break;
        case DVD_STATE_RETRY:
            file->file.status = RTFILE_STATUS_ERROR;
            fileSystem->status = RTFS_STATUS_WRONGMEDIA;
            lbl_805EDE90 = RTGCNFS_ERROR_RETRY;
            GCNFSError(fileSystem, RTGCNFS_ERROR_RETRY);
            break;
        case DVD_STATE_BUSY:
            if (lbl_805EDE90 != RTGCNFS_ERROR_NONE || file->file.status == RTFILE_STATUS_ERROR) {
                GCNFSUpdateDriveState(fileSystem, driveStatus);
            } else {
                file->file.status = RTFILE_STATUS_BUSY;
                lbl_805EDE90 = RTGCNFS_ERROR_NONE;
            }
            break;
        case DVD_STATE_END:
        case DVD_STATE_WAITING:
        case DVD_STATE_MOTOR_STOPPED:
        case DVD_STATE_PAUSING:
            file->file.status = RTFILE_STATUS_ERROR;
            GCNFSError(fileSystem, RTGCNFS_ERROR_OTHER);
            break;
        default:
            GCNFSError(fileSystem, RTGCNFS_ERROR_OTHER);
            break;
        }
    } while (driveStatus != DVD_STATE_END);

    if (driveStatus == DVD_STATE_END) {
        RwInt32 numRead = (RwInt32)file->fileInfo.cb.userData;

        if (numRead < 0) {
            numRead = 0;
        }
        file->file.status = RTFILE_STATUS_READY;
        return numRead;
    }
    return 0;
}

/* Inferred cast macro. RtFile is the first member. The read callback takes the generic file,
 * while the cache and DVD operations need the enclosing object. */
#define GCNFILE(file) ((RtGCNFile *)(file))

/* Reads from the file's position. The device reads whole aligned blocks, so a synchronous read
 * that is not aligned goes through the file's cache; an asynchronous one must be aligned */
RwUInt32 fn_8047AC10(RtFile *file, void *buffer, RwUInt32 length) {
    RwInt32 remaining;
    RwInt32 numCopied;
    RwInt32 bufferMisalign;
    RwInt32 positionMisalign;
    RwInt32 numFailed = 0;

    file->initialPos.supportValue = file->position.supportValue;
    if (file->isAsync) {
        file->outstandingFileOp = RTFS_FILEOP_READ;
    }
    if (length == 0) {
        return 0;
    }
    if (file->position.supportValue + length > file->length.supportValue) {
        length = (RwUInt32)(file->length.supportValue - file->position.supportValue);
        if (file->isAsync) {
            length = rtGCNFSBLOCKALIGN(length);
        }
    }
    if (length == 0) {
        return 0;
    }

    remaining = length;
    /* size_t has pointer width on GameCube and the supported hosts. */
    bufferMisalign = (size_t)buffer & 31;
    positionMisalign = (RwInt32)file->position.supportValue & 31;
    if (file->isAsync) {
        RwInt32 lengthMisalign = remaining % 32;

        if (bufferMisalign == 0 && positionMisalign == 0 && lengthMisalign == 0) {
            while (remaining > 0 && numFailed < 1) {
                remaining = fn_8047A978(GCNFILE(file), buffer, remaining,
                                        (RwInt32)file->position.supportValue, file->isAsync);
                if (remaining > 0) {
                    file->position.supportValue += remaining;
                    remaining = 0;
                    numFailed = 0;
                    GCNFILE(file)->cacheValid = FALSE;
                    GCNFILE(file)->cacheOffset = 0;
                } else {
                    numFailed++;
                }
            }
            if (remaining > 0) {
                return 0;
            }
        } else {
            OSReport("Unaligned async read failed\n");
            if (bufferMisalign != 0) {
                OSReport("Buffer offset not multiple of 32 %p\n", buffer);
            }
            if (positionMisalign != 0) {
                /* (sic) %d prints the address of the copy that is passed, not the position */
                OSReport("File pointer offset not multiple of 32 %d\n", file->position);
            }
            if (lengthMisalign != 0) {
                OSReport("Num bytes to read not multiple of 32 %d\n", remaining);
            }
            return 0;
        }
        /* A failed async start returns zero from fn_8047A978. That leaves remaining at zero,
         * so this still reports the requested length without advancing the file position. */
        return length;
    }

    while (remaining > 0 && numFailed < 1) {
        RwInt32 numBytes; /* to read from the device, then the bytes it read */

        OSYieldThread();
        if (file->position.supportValue < 0 ||
            file->position.supportValue >= file->length.supportValue) {
            return 0;
        }
        if (bufferMisalign == 0 && positionMisalign == 0 && remaining >= 32) {
            numBytes = remaining & ~31;
            numBytes = fn_8047A978(GCNFILE(file), buffer, numBytes,
                                   (RwInt32)file->position.supportValue, file->isAsync);
            if (numBytes > 0) {
                remaining -= numBytes;
                file->position.supportValue += numBytes;
                buffer = (RwUInt8 *)buffer + numBytes;
                numFailed = 0;
                GCNFILE(file)->cacheValid = FALSE;
                GCNFILE(file)->cacheOffset = 0;
            } else {
                numFailed++;
            }
        } else if (file->isAsync) {
            OSReport("Error: Unaligned async read failed\n");
            return 0;
        } else if (GCNFILE(file)->cacheValid == TRUE) {
            numCopied = GCNFILE(file)->cacheSize - GCNFILE(file)->cacheOffset;

            if (remaining < numCopied) {
                numCopied = remaining;
            }
            memcpy(buffer, GCNFILE(file)->cache + GCNFILE(file)->cacheOffset, numCopied);
            bufferMisalign += numCopied;
            bufferMisalign %= 32;
            GCNFILE(file)->cacheOffset += numCopied;
            if (GCNFILE(file)->cacheOffset >= GCNFILE(file)->cacheSize) {
                GCNFILE(file)->cacheValid = FALSE;
                GCNFILE(file)->cacheOffset = 0;
            }
            file->position.supportValue += numCopied;
            remaining -= numCopied;
            buffer = (RwUInt8 *)buffer + numCopied;
            positionMisalign += numCopied;
            positionMisalign %= 32;
        } else {
            /* fill the cache from the aligned block the position is in */
            RwInt32 alignedLength = (RwInt32)rtGCNFSBLOCKALIGN(file->length.supportValue);
            RwInt32 blockStart = (RwInt32)(file->position.supportValue - positionMisalign);

            numBytes = GCNFILE(file)->cacheSize;
            if (alignedLength < numBytes + blockStart) {
                numBytes = alignedLength - blockStart;
            }
            numBytes = fn_8047A978(GCNFILE(file), GCNFILE(file)->cache, numBytes, blockStart,
                                   file->isAsync);
            if (numBytes > 0) {
                GCNFILE(file)->cacheOffset = positionMisalign;
                numFailed = 0;
                GCNFILE(file)->cacheValid = TRUE;
            } else {
                numFailed++;
            }
        }
    }
    if (!file->isAsync) {
        file->status = RTFILE_STATUS_READY;
    } else {
        file->status = RTFILE_STATUS_BUSY;
    }
    return length - remaining;
}

#undef GCNFILE

/* The disc cannot be written */
RwUInt32 fn_8047B050(RtFile *file, const void *buffer, RwUInt32 length) {
    file->error = RTFILE_ERROR_FILESYSTEM;
    return 0;
}

RtInt64 fn_8047B060(RtFile *file, RwInt32 offset, RtFileSeekMethod origin) {
    RtGCNFile *gcnFile = (RtGCNFile *)file;

    switch (origin) {
    case RTFILE_POS_BEGIN:
        file->position.supportValue = offset;
        gcnFile->cacheValid = FALSE;
        gcnFile->cacheOffset = 0;
        break;
    case RTFILE_POS_CURRENT:
        file->position.supportValue += offset;
        if (gcnFile->cacheValid) {
            /* keep the cache while the position stays inside it */
            gcnFile->cacheOffset += offset;
            if (gcnFile->cacheOffset >= gcnFile->cacheSize || gcnFile->cacheOffset < 0) {
                gcnFile->cacheValid = FALSE;
                gcnFile->cacheOffset = 0;
            }
        }
        break;
    case RTFILE_POS_END:
        file->position.supportValue = file->length.supportValue + offset;
        gcnFile->cacheValid = FALSE;
        gcnFile->cacheOffset = 0;
        break;
    }
    if (!file->isAsync) {
        file->status = RTFILE_STATUS_READY;
    } else {
        file->status = RTFILE_STATUS_BUSY;
    }
    return file->position;
}

/* Polls the device for a pending operation, reporting device errors and completing the
 * operation once its command block is done; returns the file's status */
RtFileStatus fn_8047B154(RtFile *file, RwInt32 unused) {
    RtGCNFile *gcnFile = (RtGCNFile *)file;
    RtFileSystem *fileSystem = file->fileSystem;
    RwInt32 driveStatus = DVDGetDriveStatus();

    switch (driveStatus) {
    case DVD_STATE_FATAL_ERROR:
        file->status = RTFILE_STATUS_ERROR;
        lbl_805EDE90 = RTGCNFS_ERROR_FATAL;
        GCNFSError(fileSystem, lbl_805EDE90);
        break;
    case DVD_STATE_NO_DISK:
        file->status = RTFILE_STATUS_ERROR;
        lbl_805EDE90 = RTGCNFS_ERROR_NODISK;
        GCNFSError(fileSystem, lbl_805EDE90);
        break;
    case DVD_STATE_COVER_OPEN:
        file->status = RTFILE_STATUS_ERROR;
        lbl_805EDE90 = RTGCNFS_ERROR_COVEROPEN;
        GCNFSError(fileSystem, lbl_805EDE90);
        break;
    case DVD_STATE_WRONG_DISK:
        file->status = RTFILE_STATUS_ERROR;
        lbl_805EDE90 = RTGCNFS_ERROR_WRONGDISK;
        GCNFSError(fileSystem, lbl_805EDE90);
        break;
    case DVD_STATE_RETRY:
        file->status = RTFILE_STATUS_ERROR;
        lbl_805EDE90 = RTGCNFS_ERROR_RETRY;
        GCNFSError(fileSystem, lbl_805EDE90);
        break;
    default:
        if (lbl_805EDE90 != RTGCNFS_ERROR_NONE || file->status == RTFILE_STATUS_ERROR) {
            if (!GCNFSUpdateDriveState(fileSystem, driveStatus)) {
                break;
            }
        }
        switch (DVDGetCommandBlockStatus(&gcnFile->fileInfo.cb)) {
        case DVD_STATE_END:
            file->status = RTFILE_STATUS_READY;
            break;
        case DVD_STATE_BUSY:
            file->status = RTFILE_STATUS_BUSY;
            break;
        case DVD_STATE_CANCELED:
            file->status = RTFILE_STATUS_READY;
            break;
        case DVD_STATE_FATAL_ERROR:
        case DVD_STATE_WAITING:
        case DVD_STATE_RETRY:
        default:
            file->status = RTFILE_STATUS_BUSY;
            break;
        }
        break;
    }
    if (file->isAsync && file->status == RTFILE_STATUS_READY) {
        if (file->outstandingFileOp == RTFS_FILEOP_READ) {
            file->outstandingSize =
                (RwInt32)(file->position.supportValue - file->initialPos.supportValue);
        }
        fn_804799C8(file);
    }
    return file->status;
}

RwBool fn_8047B384(RtFile *file) {
    return DVDCancelAsync(&((RtGCNFile *)file)->fileInfo.cb, NULL);
}

RtFileStatus fn_8047B3AC(RtFile *file) {
    if (file->status != RTFILE_STATUS_CLOSED) {
        fn_8047B154(file, 0);
    }
    return file->status;
}

RwBool fn_8047B3EC(RtFileSystem *fileSystem, const RwChar *name) {
    return _rtFSFileExists(fileSystem, name);
}

RtFileSystem *fn_8047B40C(RwInt32 maxNbOpenFiles, RwUInt8 *cacheBuffers, RwInt32 cacheSize,
                          const RwChar *deviceName, const RwChar *name) {
    RtGCNFileSystem *gcnFileSystem;
    RwInt32 i;
    RtGCNFile *files;

    if (RtFSManagerGetFileSystemFromName(name) != NULL) {
        return NULL;
    }
    gcnFileSystem = RwMalloc(sizeof(RtGCNFileSystem), rwMEMHINTDUR_GLOBAL | rwID_FILESYSTEM);
    gcnFileSystem->fileSystem.fsGetObject = fn_8047A7C8;
    gcnFileSystem->fileSystem.fsClose = fn_8047A7F4;
    gcnFileSystem->fileSystem.fsGetDeviceName = fn_8047A7EC;
    gcnFileSystem->fileSystem.fsFileFunc.open = fn_8047A824;
    gcnFileSystem->fileSystem.fsFileFunc.close = fn_8047A938;
    gcnFileSystem->fileSystem.fsFileFunc.read = fn_8047AC10;
    gcnFileSystem->fileSystem.fsFileFunc.write = fn_8047B050;
    gcnFileSystem->fileSystem.fsFileFunc.setPosition = fn_8047B060;
    gcnFileSystem->fileSystem.fsFileFunc.sync = fn_8047B154;
    gcnFileSystem->fileSystem.fsFileFunc.abort = fn_8047B384;
    gcnFileSystem->fileSystem.fsFileFunc.isEOF = _rtFSIsEOF;
    gcnFileSystem->fileSystem.fsFileFunc.getStatus = fn_8047B3AC;
    gcnFileSystem->fileSystem.fsFileFunc.fExists = fn_8047B3EC;
    gcnFileSystem->files =
        RwCalloc(maxNbOpenFiles, sizeof(RtGCNFile), rwMEMHINTDUR_GLOBAL | rwID_FILESYSTEM);
    files = gcnFileSystem->files;
    for (i = 0; i < maxNbOpenFiles; i++) {
        files[i].file.fileSystem = &gcnFileSystem->fileSystem;
        files[i].cache = cacheBuffers + i * cacheSize;
        files[i].cacheSize = cacheSize;
        files[i].cacheValid = FALSE;
        files[i].cacheOffset = 0;
    }
    if (_rtFSInit(&gcnFileSystem->fileSystem, maxNbOpenFiles, name, deviceName) !=
        RTFS_ERROR_NOERROR) {
        RwFree(gcnFileSystem->files);
        RwFree(gcnFileSystem);
        return NULL;
    }
    return &gcnFileSystem->fileSystem;
}
