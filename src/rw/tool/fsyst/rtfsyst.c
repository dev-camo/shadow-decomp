/* RenderWare file system toolkit: setting up file systems, device names and paths, and the
 * default file operations. */
#include "rw/rtfsyst.h"
#include <string.h>

RwInt32 _rtFSInit(RtFileSystem *fileSystem, RwInt32 maxNbOpenFiles, const RwChar *name,
                  const RwChar *deviceName) {
    RwInt32 i;
    RwInt32 result;

    if (_rtFSManagerIsNewFSRegistrable()) {
        if (_rtFSManagerIsFSNameInUse(name)) {
            return RTFS_ERROR_FILESYSTEMNAMEINUSE;
        }
        rwstrcpy(fileSystem->name, name);
        fileSystem->maxNbOpenFiles = maxNbOpenFiles;
        fileSystem->defaultToAsync = FALSE;
        for (i = 0; i < maxNbOpenFiles; i++) {
            RtFile *file = fileSystem->fsGetObject(fileSystem, i);

            file->status = RTFILE_STATUS_CLOSED;
            file->isAsync = fileSystem->defaultToAsync;
        }
    } else {
        return RTFS_ERROR_TOOMANYFILESYSTEMS;
    }
    fileSystem->deviceName = NULL;
    result = RtFileSystemSetDeviceName(fileSystem, deviceName);
    if (result != RTFS_ERROR_NOERROR) {
        return result;
    }
    fileSystem->status = RTFS_STATUS_READY;
    fileSystem->CallBacks.registerCallBack = NULL;
    fileSystem->CallBacks.unregisterCallBack = NULL;
    return RTFS_ERROR_NOERROR;
}

const RwChar *_rtGetFileNameFromDeviceName(const RwChar *path) {
    const RwChar *character;
    RwInt32 i = 0;

    character = path;

    while (i < (RwInt32)rwstrlen(path)) {
        if (*character == ':') {
            path += i + 1;
            break;
        }
        i++;
        character++;
    }
    return path;
}

/* Copies a prefix and then a path into a buffer, with the path's slashes and backslashes replaced
 * by a separator; returns NULL if they do not fit */
RwChar *_rtFSBuildFileName(RwChar *buffer, RwInt32 bufferSize, const RwChar *prefix,
                           const RwChar *path, RwChar separator) {
    RwInt32 prefixLength = strlen(prefix);
    RwInt32 pathLength = strlen(path);
    const RwChar *in;
    RwChar *out;
    RwInt32 i;

    if (prefixLength + pathLength > bufferSize - 1) {
        return NULL;
    }
    rwstrcpy(buffer, prefix);
    in = path;
    out = buffer + prefixLength;
    /* the path's terminator is copied too */
    for (i = 0; i <= pathLength; i++) {
        const RwChar character = *in;

        if (character == '/' || character == '\\') {
            *out = separator;
        } else {
            *out = character;
        }
        out++;
        in++;
    }
    return buffer;
}

RwBool _rtFSFileExists(RtFileSystem *fileSystem, const RwChar *name) {
    RtFile *file = _rtFSManagerFOpenOnFS(fileSystem, name, RTFILE_ACCESS_OPEN_READ, NULL, NULL);

    if (file != NULL) {
        fileSystem->fsFileFunc.close(file);
        return TRUE;
    }
    return FALSE;
}

RwBool _rtFSIsEOF(RtFile *file) {
    if (file->position.supportValue == -1) {
        return TRUE;
    }
    return file->position.supportValue >= file->length.supportValue;
}

void _rtFileSystemTriggerCallBack(RtFileSystem *fileSystem, RwInt32 notification) {
    switch (notification) {
    case RTFS_NOTIFY_REGISTER:
        if (fileSystem->CallBacks.registerCallBack != NULL) {
            fileSystem->CallBacks.registerCallBack(fileSystem->name);
        }
        break;
    case RTFS_NOTIFY_UNREGISTER:
        if (fileSystem->CallBacks.unregisterCallBack != NULL) {
            fileSystem->CallBacks.unregisterCallBack(fileSystem->name);
        }
        break;
    }
}

RwInt32 RtFileSystemSetDeviceName(RtFileSystem *fileSystem, const RwChar *deviceName) {
    if (_rtGetFileSystemFromDeviceName(deviceName) == NULL) {
        if (fileSystem->deviceName != NULL) {
            RwFree(fileSystem->deviceName);
        }
        fileSystem->deviceName =
            RwMalloc(rwstrlen(deviceName) + 1, rwMEMHINTDUR_GLOBAL | rwID_FILESYSTEM);
        rwstrcpy(fileSystem->deviceName, deviceName);
    } else {
        return RTFS_ERROR_FILESYSTEMDEVICENAMEREGISTERED;
    }
    return RTFS_ERROR_NOERROR;
}

void fn_804799B8(RtFileSystem *fileSystem, RwBool defaultToAsync) {
    fileSystem->defaultToAsync = defaultToAsync;
}

RwBool fn_804799C0(RtFileSystem *fileSystem) {
    return fileSystem->defaultToAsync;
}

void fn_804799C8(RtFile *file) {
    if (file != NULL && file->isAsync) {
        /* Matching workaround: one local holds first the operation that completed, then its
         * result, and the operation is copied for the callback. The original keeps the operation
         * in the result's register (r4) and copies it to the callback's argument register
         * (mr r6,r4) after the test for a position operation; separate locals for the operation
         * and the result move that copy or the register (at least 6 raw differing words, USA, in
         * every form tried). Revisit when the original form of the completion is found. */
        RwInt32 value = file->outstandingFileOp;

        if (value != RTFS_FILEOP_NONE && file->outstandingCB != NULL) {
            RtFSFileOperation operation = value;

            if (operation == RTFS_FILEOP_SEEK) {
                value = (RwInt32)file->position.supportValue;
            } else {
                value = file->outstandingSize;
            }
            file->outstandingFileOp = RTFS_FILEOP_NONE;
            file->outstandingCB(file, value, file->status, operation, file->outstandingCBData);
        } else {
            file->outstandingFileOp = RTFS_FILEOP_NONE;
        }
    }
}
