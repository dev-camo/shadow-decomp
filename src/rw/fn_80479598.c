/* RenderWare file system toolkit: setting up file systems, device names and paths, and the
 * default file operations. The original file is probably rtfsyst.c (inferred): a debug build of
 * another GameCube game with this version of the library has a file of that name with the types of
 * a file system and its files, but with no functions. */
#include "rw/rtfsyst.h"
#include <string.h>

RwInt32 fn_80479598(RtFileSystem *fileSystem, RwInt32 maxNbOpenFiles, const RwChar *name,
                    const RwChar *deviceName) {
    RwInt32 i;
    RwInt32 result;

    if (fn_80479B48()) {
        if (fn_80479D08(name)) {
            return RTFS_ERROR_FSNAMEINUSE;
        }
        rwstrcpy(fileSystem->name, name);
        fileSystem->maxNbOpenFiles = maxNbOpenFiles;
        fileSystem->asyncMode = FALSE;
        for (i = 0; i < maxNbOpenFiles; i++) {
            RtFile *file = fileSystem->getFile(fileSystem, i);

            file->status = RTFILE_STATUS_FREE;
            file->field_0x18 = fileSystem->asyncMode;
        }
    } else {
        return RTFS_ERROR_TOOMANYFS;
    }
    fileSystem->deviceName = NULL;
    result = fn_804798FC(fileSystem, deviceName);
    if (result != RTFS_ERROR_NOERROR) {
        return result;
    }
    fileSystem->field_0x8 = 2;
    fileSystem->registerNotify = NULL;
    fileSystem->unregisterNotify = NULL;
    return RTFS_ERROR_NOERROR;
}

const RwChar *fn_80479698(const RwChar *path) {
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
RwChar *fn_8047971C(RwChar *buffer, RwInt32 bufferSize, const RwChar *prefix, const RwChar *path,
                    RwChar separator) {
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

RwBool fn_804797F0(RtFileSystem *fileSystem, const RwChar *name) {
    RtFile *file = fn_80479DCC(fileSystem, name, RTFILE_MODE_READ, NULL, NULL);

    if (file != NULL) {
        fileSystem->fileClose(file);
        return TRUE;
    }
    return FALSE;
}

RwBool fn_80479848(RtFile *file) {
    if (file->position.supportValue == -1) {
        return TRUE;
    }
    return file->position.supportValue >= file->length.supportValue;
}

void fn_80479894(RtFileSystem *fileSystem, RwInt32 notification) {
    switch (notification) {
    case RTFS_NOTIFY_REGISTER:
        if (fileSystem->registerNotify != NULL) {
            fileSystem->registerNotify(fileSystem->name);
        }
        break;
    case RTFS_NOTIFY_UNREGISTER:
        if (fileSystem->unregisterNotify != NULL) {
            fileSystem->unregisterNotify(fileSystem->name);
        }
        break;
    }
}

RwInt32 fn_804798FC(RtFileSystem *fileSystem, const RwChar *deviceName) {
    if (fn_80479FD0(deviceName) == NULL) {
        if (fileSystem->deviceName != NULL) {
            RwFree(fileSystem->deviceName);
        }
        fileSystem->deviceName =
            RwMalloc(rwstrlen(deviceName) + 1, rwMEMHINTDUR_GLOBAL | rwID_FILESYSTEM);
        rwstrcpy(fileSystem->deviceName, deviceName);
    } else {
        return RTFS_ERROR_DEVICENAMEINUSE;
    }
    return RTFS_ERROR_NOERROR;
}

void fn_804799B8(RtFileSystem *fileSystem, RwBool asyncMode) {
    fileSystem->asyncMode = asyncMode;
}

RwBool fn_804799C0(RtFileSystem *fileSystem) {
    return fileSystem->asyncMode;
}

void fn_804799C8(RtFile *file) {
    if (file != NULL && file->field_0x18) {
        /* Matching workaround: one local holds first the operation that completed, then its
         * result, and the operation is copied for the callback. The original keeps the operation
         * in the result's register (r4) and copies it to the callback's argument register
         * (mr r6,r4) after the test for a position operation; separate locals for the operation
         * and the result move that copy or the register (at least 6 raw differing words, USA, in
         * every form tried). Revisit when the original form of the completion is found. */
        RwInt32 value = file->asyncStatus;

        if (value != RTFILE_ASYNC_IDLE && file->callBack != NULL) {
            RwInt32 asyncStatus = value;

            if (asyncStatus == RTFILE_ASYNC_SETPOSITION) {
                value = (RwInt32)file->position.supportValue;
            } else {
                value = file->asyncResult;
            }
            file->asyncStatus = RTFILE_ASYNC_IDLE;
            file->callBack(file, value, file->status, asyncStatus, file->callBackData);
        } else {
            file->asyncStatus = RTFILE_ASYNC_IDLE;
        }
    }
}
