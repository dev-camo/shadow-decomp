/* RenderWare file system manager: the registered file systems, finding them by name and by the
 * device name a path starts with, opening files on them, and the file functions RenderWare reads
 * and writes through. A debug build of another GameCube game with this version of the library has
 * the file functions, except for the line reader, in rtfsmgr.c. */
#include "rw/rtfsyst.h"
#include <dolphin/os.h>
#include <string.h>

/* The longest device name a path may start with, its colon and terminator included */
#define rtFSMANAGERMAXDEVICENAME 100

/* The origins of the standard seek (no project header defines them) */
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

static RtFSManager fsm;
static RtFileSystem *defaultFileSystem;

RwBool RtFSManagerOpen(RwInt32 maxNbFS) {
    fsm.curNbFS = 0;
    fsm.maxNbFS = maxNbFS;
    fsm.CallBacks.errorCallBack = NULL;
    defaultFileSystem = NULL;
    fsm.fs.link.next = NULL;
    fsm.isOpened = TRUE;
    return TRUE;
}

void fn_80479A80(void) {
    if (fsm.isOpened == TRUE) {
        RtFileSystem *next;
        RtFileSystem *fileSystem = (RtFileSystem *)fsm.fs.link.next;

        while (fileSystem != NULL) {
            next = (RtFileSystem *)fileSystem->next;

            fileSystem->fsClose(fileSystem);
            RwFree(fileSystem->deviceName);
            fileSystem->deviceName = NULL;
            _rtFileSystemTriggerCallBack(fileSystem, RTFS_NOTIFY_UNREGISTER);
            RwFree(fileSystem);
            fileSystem = next;
        }
        fsm.isOpened = FALSE;
        fsm.curNbFS = 0;
    }
}

/* Reports an error to the manager's error callback. The compiler expanded this function; a debug
 * build of another GameCube game with this version of the library has it as a function of its own,
 * with this name and an integer as its result. What the result says is inferred. */
static inline RwBool TkFSManagerTriggerErrorCallBack(RtFSManagerError err) {
    if (fsm.CallBacks.errorCallBack != NULL) {
        fsm.CallBacks.errorCallBack(err);
        return TRUE;
    }
    return FALSE;
}

RwBool _rtFSManagerIsNewFSRegistrable(void) {
    if (fsm.maxNbFS > 0 && fsm.curNbFS + 1 > fsm.maxNbFS) {
        TkFSManagerTriggerErrorCallBack(RTFSM_ERROR_NOTREGISTRABLE);
        return FALSE;
    }
    return TRUE;
}

RwBool RtFSManagerRegister(RtFileSystem *fileSystem) {
    if (_rtFSManagerIsNewFSRegistrable()) {
        if (RtFSManagerGetFileSystemFromName(fileSystem->name) == NULL) {
            _rtFileSystemTriggerCallBack(fileSystem, RTFS_NOTIFY_REGISTER);
            fileSystem->next = fsm.fs.link.next;
            fsm.fs.link.next = (RwSLLink *)fileSystem;
            fsm.curNbFS++;
            return TRUE;
        }
        return FALSE;
    }
    return FALSE;
}

RtFileSystem *RtFSManagerGetFileSystemFromName(const RwChar *name) {
    RtFileSystem *fileSystem;

    for (fileSystem = (RtFileSystem *)fsm.fs.link.next; fileSystem != NULL;
         fileSystem = (RtFileSystem *)fileSystem->next) {
        if (rwstrcmp(fileSystem->name, name) == 0) {
            return fileSystem;
        }
    }
    TkFSManagerTriggerErrorCallBack(RTFSM_ERROR_NOFS);
    return NULL;
}

RwBool _rtFSManagerIsFSNameInUse(const RwChar *name) {
    if (RtFSManagerGetFileSystemFromName(name) != NULL) {
        TkFSManagerTriggerErrorCallBack(RTFSM_ERROR_FSNAMEINUSE);
        return TRUE;
    }
    return FALSE;
}

RtFile *_rtFSManagerFOpenOnFS(RtFileSystem *fileSystem, const RwChar *name, RtFileAccessFlag mode,
                              RtFileCallBack callBack, void *callBackData) {
    RtFile *file = NULL;

    if (fileSystem != NULL) {
        RwInt32 i;

        /* take a free file before anything else can */
        OSDisableInterrupts();
        for (i = 0; i < fileSystem->maxNbOpenFiles; i++) {
            RtFile *candidate = fileSystem->fsGetObject(fileSystem, i);

            if (candidate->status == RTFILE_STATUS_CLOSED) {
                file = candidate;
                candidate->status = RTFILE_STATUS_OPENING;
                break;
            }
        }
        OSEnableInterrupts();

        if (file == NULL) {
            _rtGetFSManager()->lastError = RTFSM_ERROR_TOOMANYOPENFILES;
            TkFSManagerTriggerErrorCallBack(RTFSM_ERROR_TOOMANYOPENFILES);
            return NULL;
        }
        if ((mode & RTFILE_ACCESS_OPEN_ASYNC) || file->isAsync) {
            file->outstandingFileOp = RTFS_FILEOP_OPEN;
            file->outstandingCB = callBack;
            file->outstandingCBData = callBackData;
        }
        if (fileSystem->defaultToAsync) {
            mode |= RTFILE_ACCESS_OPEN_ASYNC;
            file->outstandingFileOp = RTFS_FILEOP_OPEN;
            file->outstandingCB = callBack;
            file->outstandingCBData = callBackData;
        }
        if (fileSystem->fsFileFunc.open(fileSystem, file, name, mode) != RTFS_ERROR_NOERROR) {
            file->status = RTFILE_STATUS_CLOSED;
            file = NULL;
        }
        if (file != NULL) {
            file->priority = 2;
        }
        return file;
    }
    TkFSManagerTriggerErrorCallBack(RTFSM_ERROR_INVALIDFS);
    return NULL;
}

RtFile *RtFSManagerFOpen(const RwChar *name, RtFileAccessFlag mode, RtFileCallBack callBack,
                         void *callBackData) {
    RtFileSystem *fileSystem = RtFSManagerGetFileSystemFromFileName(name);

    if (fileSystem != NULL) {
        return _rtFSManagerFOpenOnFS(fileSystem, name, mode, callBack, callBackData);
    }
    return NULL;
}

RtFSManager *_rtGetFSManager(void) {
    return &fsm;
}

RtFileSystem *_rtGetFileSystemFromDeviceName(const RwChar *deviceName) {
    RtFileSystem *fileSystem;

    for (fileSystem = (RtFileSystem *)fsm.fs.link.next; fileSystem != NULL;
         fileSystem = (RtFileSystem *)fileSystem->next) {
        if (rwstricmp(deviceName, fileSystem->deviceName) == 0) {
            return fileSystem;
        }
    }
    return NULL;
}

RtFileSystem *RtFSManagerGetFileSystemFromFileName(const RwChar *path) {
    if (fsm.curNbFS != 0) {
        RwUInt32 length = rwstrlen(path);
        RwChar deviceName[rtFSMANAGERMAXDEVICENAME];
        RwUInt32 i;

        for (i = 0; i < length; i++) {
            if (path[i] == ':') {
                RtFileSystem *fileSystem;

                strncpy(deviceName, path, i + 1);
                deviceName[i + 1] = '\0';
                fileSystem = _rtGetFileSystemFromDeviceName(deviceName);
                if (fileSystem != NULL) {
                    return fileSystem;
                }
            }
        }
        if (defaultFileSystem != NULL) {
            return defaultFileSystem;
        }
    }
    TkFSManagerTriggerErrorCallBack(RTFSM_ERROR_NOFS);
    return NULL;
}

void RtFSManagerSetDefaultFileSystem(RtFileSystem *fileSystem) {
    defaultFileSystem = fileSystem;
}

RtFileSystem *RtFSManagerGetDefaultFileSystem(void) {
    return defaultFileSystem;
}

/* Opens a file with a standard access mode string */
void *RwFopen(const RwChar *name, const RwChar *access) {
    RtFileAccessFlag mode = 0;
    RwBool update = FALSE;
    RwBool binary = FALSE;
    RtFileSystem *fileSystem;

    if (strstr(access, "+") != NULL) {
        update = TRUE;
    }
    if (strstr(access, "b") != NULL) {
        binary = TRUE;
    }
    if (strstr(access, "r") != NULL) {
        mode |= RTFILE_ACCESS_OPEN_READ;
        if (update) {
            mode |= RTFILE_ACCESS_OPEN_WRITE;
            mode |= RTFILE_ACCESS_OPEN_APPEND;
        }
    }
    if (strstr(access, "w") != NULL) {
        mode |= RTFILE_ACCESS_OPEN_WRITE;
        mode |= RTFILE_ACCESS_OPEN_CREATE;
        if (update) {
            mode |= RTFILE_ACCESS_OPEN_READ;
        }
    }
    if (strstr(access, "a") != NULL) {
        mode |= RTFILE_ACCESS_OPEN_WRITE;
        mode |= RTFILE_ACCESS_OPEN_APPEND;
        if (update) {
            mode |= RTFILE_ACCESS_OPEN_READ;
        }
        if (binary) {
            mode |= RTFILE_ACCESS_OPEN_CREATE;
        }
    }
    fileSystem = RtFSManagerGetFileSystemFromFileName(name);
    if (fileSystem != NULL) {
        return _rtFSManagerFOpenOnFS(fileSystem, name, mode, NULL, NULL);
    }
    return NULL;
}

RwInt32 RwFclose(void *fptr) {
    RtFileSystem *fileSystem;
    RtFile *file = fptr;

    fileSystem = file->fileSystem;
    OSDisableInterrupts();
    file->status = RTFILE_STATUS_CLOSED;
    fileSystem->fsFileFunc.close(file);
    OSEnableInterrupts();
    return 0;
}

RwUInt32 RwFread(void *buffer, RwUInt32 size, RwUInt32 count, void *fptr) {
    RtFile *file = fptr;
    RwUInt32 bytesRead = file->fileSystem->fsFileFunc.read(file, buffer, size * count);

    return bytesRead / size;
}

RwUInt32 RwFwrite(const void *buffer, RwUInt32 size, RwUInt32 count, void *fptr) {
    RtFile *file = fptr;
    RwUInt32 bytesWritten = file->fileSystem->fsFileFunc.write(file, buffer, size * count);

    return bytesWritten / size;
}

RwInt32 RwFseek(void *fptr, RwInt32 offset, RwInt32 origin) {
    RtFileSystem *fileSystem;
    RtFile *file = fptr;

    fileSystem = file->fileSystem;
    if (file->isAsync) {
        file->outstandingFileOp = RTFS_FILEOP_SEEK;
        file->status = RTFILE_STATUS_BUSY;
    }
    switch (origin) {
    case SEEK_CUR:
        fileSystem->fsFileFunc.setPosition(file, offset, RTFILE_POS_CURRENT);
        break;
    case SEEK_END:
        fileSystem->fsFileFunc.setPosition(file, offset, RTFILE_POS_END);
        break;
    case SEEK_SET:
        fileSystem->fsFileFunc.setPosition(file, offset, RTFILE_POS_BEGIN);
        break;
    default:
        return -1;
    }
    return 0;
}

/* Reads a line of at most maxLen - 1 characters, ending after its newline; carriage returns
 * before a newline are dropped, and the file is left just after the line */
RwChar *fn_8047A518(RwChar *buffer, RwInt32 maxLen, void *fptr) {
    RtFile *file = fptr;
    RwInt32 i = 0;
    RwInt32 numRead = RwFread(buffer, 1, maxLen - 1, file);

    if (numRead == 0) {
        return NULL;
    }
    while (i < numRead) {
        if (buffer[i] == '\n') {
            buffer[++i] = '\0';
            /* the offset from the end of the read back to just after the newline */
            i -= numRead;
            RwFseek(file, i, SEEK_CUR);
            return buffer;
        }
        if (buffer[i] == '\r') {
            if (i < numRead - 1 && buffer[i + 1] == '\n') {
                //! @bug Removing CR shifts the tail left by one byte. If anything follows LF,
                //! the ranges overlap. Portable builds use memmove for the same shift.
#ifdef SHADOW_MATCHING
                memcpy(&buffer[i], &buffer[i + 1], numRead - i - 1);
#else
                memmove(&buffer[i], &buffer[i + 1], numRead - i - 1);
#endif
                numRead--;
            } else {
                i++;
            }
        } else {
            i++;
        }
    }
    buffer[numRead] = '\0';
    return buffer;
}

RwBool RwFeof(void *fptr) {
    RtFile *file = fptr;

    return file->fileSystem->fsFileFunc.isEOF(file);
}

RwBool RwFexist(const RwChar *name) {
    RtFileSystem *fileSystem = RtFSManagerGetFileSystemFromFileName(name);

    if (fileSystem == NULL) {
        return FALSE;
    }
    return fileSystem->fsFileFunc.fExists(fileSystem, name);
}

RwInt32 RwFtell(void *fptr) {
    RtFile *file = fptr;

    return (RwInt32)file->position.supportValue;
}
