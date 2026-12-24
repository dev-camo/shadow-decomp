#ifndef RW_RTFSYST_H
#define RW_RTFSYST_H

#include "rw/rwcore.h"
#include "layout_check.h"

/* RenderWare file system toolkit: file systems registered with a manager under a name and a
 * device name, and the files they open. The type names follow the RenderWare 3 RtFileSystem
 * toolkit; the member names are inferred from the code that uses them unless noted, and only the
 * members used so far are mapped. */

#ifdef __cplusplus
extern "C" {
#endif

typedef struct RtFile RtFile;
typedef struct RtFileSystem RtFileSystem;

/* The toolkit's plugin ID, for its memory hints (inferred) */
#define rwID_FILESYSTEM 0x1BE

/* The errors of a file system */
typedef enum RtFileSystemError {
    RTFS_ERROR_NOERROR = 1,
    RTFS_ERROR_TOOMANYFILESYSTEMS = 2,  /* the manager has no room for another file system */
    RTFS_ERROR_FILENOTFOUND = 3,        /* a device could not find the file to open */
    RTFS_ERROR_WRITEPROTECTED = 4,      /* a device cannot open the file in the requested mode */
    RTFS_ERROR_FILENAMETOOLONG = 5,     /* the path, with the device's prefix, is too long */
    RTFS_ERROR_FILESYSTEMNAMEINUSE = 6, /* a file system of that name is registered */
    /* a file system of that device name is registered */
    RTFS_ERROR_FILESYSTEMDEVICENAMEREGISTERED = 7,
    RTFS_ERROR_TYPEFORCEENUMSIZEINT = 0x7FFFFFFF
} RtFileSystemError;

/* The errors of the file system manager, which its error callback gets */
typedef enum RtFSManagerError {
    RTFSM_ERROR_NOERROR = 1,
    RTFSM_ERROR_INSTALL = 2,
    RTFSM_ERROR_UNINSTALL = 3,
    RTFSM_ERROR_INVALIDFS = 4,        /* opening a file without a file system */
    RTFSM_ERROR_NOTREGISTRABLE = 5,   /* registering more file systems than it has room for */
    RTFSM_ERROR_NOFS = 6,             /* no file system of that name or device */
    RTFSM_ERROR_FSNAMEINUSE = 7,      /* a file system of that name is registered */
    RTFSM_ERROR_TOOMANYOPENFILES = 8, /* the file system has no free file */
    RTFSM_ERROR_TYPEFORCEENUMSIZEINT = 0x7FFFFFFF
} RtFSManagerError;

/* The states of a file system */
typedef enum RtFileSystemStatus {
    RTFS_STATUS_NOTREADY = 1,
    RTFS_STATUS_READY = 2,
    RTFS_STATUS_DOOROPEN = 3,
    RTFS_STATUS_NOMEDIA = 4,
    RTFS_STATUS_WRONGMEDIA = 5,
    RTFS_STATUS_RETRYING = 6,
    RTFS_STATUS_FATAL = 7,
    RTFS_STATUS_TYPEFORCEENUMSIZEINT = 0x7FFFFFFF
} RtFileSystemStatus;

/* The states of a file */
typedef enum RtFileStatus {
    RTFILE_STATUS_CLOSED = 1,  /* not open */
    RTFILE_STATUS_READY = 2,   /* open, with nothing pending */
    RTFILE_STATUS_BUSY = 3,    /* while an operation is pending */
    RTFILE_STATUS_ERROR = 4,   /* the last operation failed */
    RTFILE_STATUS_OPENING = 5, /* taken by an open in progress */
    RTFILE_STATUS_TYPEFORCEENUMSIZEINT = 0x7FFFFFFF
} RtFileStatus;

/* The errors of a file */
typedef enum RtFileError {
    RTFILE_ERROR_NOERROR = 1,
    RTFILE_ERROR_FILESYSTEM = 2,
    RTFILE_ERROR_FILE = 3,
    RTFILE_ERROR_DISKFULL = 4,
    RTFILE_ERROR_TYPEFORCEENUMSIZEINT = 0x7FFFFFFF
} RtFileError;

/* The asynchronous operations of a file */
typedef enum RtFSFileOperation {
    RTFS_FILEOP_NONE = 1,
    RTFS_FILEOP_OPEN = 2,
    RTFS_FILEOP_CLOSE = 3,
    RTFS_FILEOP_SEEK = 4, /* a seek; reports the new position when it completes */
    RTFS_FILEOP_READ = 5, /* a read; reports the bytes read when it completes */
    RTFS_FILEOP_TYPEFORCEENUMSIZEINT = 0x7FFFFFFF
} RtFSFileOperation;

/* The flags that a file is opened with */
typedef enum RtFileAccessFlag {
    RTFILE_ACCESS_OPEN_READ = 0x1,
    RTFILE_ACCESS_OPEN_WRITE = 0x2,
    RTFILE_ACCESS_OPEN_CREATE = 0x4,
    RTFILE_ACCESS_OPEN_APPEND = 0x8,
    RTFILE_ACCESS_OPEN_ASYNC = 0x10, /* completion is reported to the file's callback */
    RTFILE_ACCESS_NO_BUFFERING = 0x20,
    RTFILE_ACCESS_TYPEFORCEENUMSIZEINT = 0x7FFFFFFF
} RtFileAccessFlag;

/* The origins of a file system's set-position function */
typedef enum RtFileSeekMethod {
    RTFILE_POS_BEGIN = 1,
    RTFILE_POS_CURRENT = 2,
    RTFILE_POS_END = 3,
    RTFILE_POS_TYPEFORCEENUMSIZEINT = 0x7FFFFFFF
} RtFileSeekMethod;

/* Called when a file's asynchronous operation completes */
typedef void (*RtFileCallBack)(RtFile *file, RwInt32 result, RwInt32 status,
                               RtFSFileOperation operation, void *data);

/* A 64-bit integer, or its two halves where a compiler has no such type. A file's position is an
 * aggregate in the original: fn_8047AC10 passes it to OSReport by copying its 8 bytes to the stack
 * and passing their address (USA (GUPE8P) 0x8047ADC0), which this compiler does not do for a 64-bit
 * integer. The type is that of a debug build of another GameCube game with this version of the
 * library, and so are the names of the members of RtFile that have it. */
typedef union RtInt64 {
    /* 0x0 */ RwInt64 supportValue;
    struct _rtInt64 {
        /* 0x0 */ RwInt32 low;
        /* 0x4 */ RwInt32 high;
    } noSupportValue;
} RtInt64;
CHECK_SIZEOF(RtInt64, 0x8);

/* A file of a file system */
struct RtFile {
    /* 0x00 */ RtInt64 length;
    /* 0x08 */ RtInt64 position;   /* -1 when unknown */
    /* 0x10 */ RtInt64 initialPos; /* the position a read started at */
    /* 0x18 */ RwBool field_0x18;  /* copied from its file system's asyncMode */
    /* 0x1C */ RwInt32 priority;   /* of its device reads; 2 once opened */
    /* 0x20 */ RtFileStatus status;
    /* 0x24 */ RtFileError error; /* RTFILE_ERROR_FILESYSTEM after a refused write */
    /* 0x28 */ RtFSFileOperation outstandingFileOp;
    /* 0x2C */ RwInt32 asyncResult; /* what an operation other than a seek reports */
    /* 0x30 */ RtFileCallBack callBack;
    /* 0x34 */ void *callBackData;
    /* 0x38 */ RtFileSystem *fileSystem;
};
CHECK_SIZEOF(struct RtFile, 0x40);

/* A file system (0x64 bytes) */
struct RtFileSystem {
    /* 0x00 */ RtFileSystem *next; /* in the manager's list */
    /* 0x04 */ RwInt32 maxNbOpenFiles;
    /* 0x08 */ RtFileSystemStatus status;
    /* 0x0C */ RwChar *deviceName;
    /* 0x10 */ RwBool asyncMode; /* its files open asynchronously, reporting to their callbacks */
    /* 0x14 */ RtFile *(*getFile)(RtFileSystem *fileSystem, RwInt32 index);
    /* 0x18 */ void (*close)(RtFileSystem *fileSystem);
    /* 0x1C */ const RwChar *(*getPathPrefix)(RtFileSystem *fileSystem); /* put before paths */
    /* 0x20 */ void (*registerNotify)(RwChar *name);   /* told the name when registered */
    /* 0x24 */ void (*unregisterNotify)(RwChar *name); /* told the name when unregistered */
    /* 0x28 */ RtFileSystemError (*fileOpen)(RtFileSystem *fileSystem, RtFile *file,
                                             const RwChar *name, RwUInt32 mode);
    /* 0x2C */ void (*fileClose)(RtFile *file);
    /* 0x30 */ RwUInt32 (*fileRead)(RtFile *file, void *buffer, RwUInt32 length);
    /* 0x34 */ RwUInt32 (*fileWrite)(RtFile *file, const void *buffer, RwUInt32 length);
    /* 0x38 */ RtInt64 (*fileSetPosition)(RtFile *file, RwInt32 offset,
                                          RtFileSeekMethod origin);      /* the new position */
    /* 0x3C */ RtFileStatus (*fileUpdate)(RtFile *file, RwInt32 unused); /* polls; its status */
    /* 0x40 */ void (*fileAbort)(RtFile *file);
    /* 0x44 */ RwBool (*fileIsEOF)(RtFile *file);
    /* 0x48 */ RtFileStatus (*fileGetStatus)(RtFile *file);
    /* 0x4C */ RwBool (*fileExists)(RtFileSystem *fileSystem, const RwChar *name);
    /* 0x50 */ RwChar name[8];
    /* 0x58 */ void *files; /* the implementation's array of its files */
    /* Told of device errors. The return type is inferred: the game's callback (fn_8032BD7C)
     * returns TRUE, and the library ignores the value. */
    /* 0x5C */ RwBool (*errorCallBack)(RwInt32 error, void *data);
    /* 0x60 */ void *errorCallBackData;
};
CHECK_SIZEOF(struct RtFileSystem, 0x64);

/* The notifications of a file system (inferred) */
#define RTFS_NOTIFY_REGISTER 1
#define RTFS_NOTIFY_UNREGISTER 2

/* file systems (inferred) */
RwInt32 _rtFSInit(RtFileSystem *fileSystem, RwInt32 maxNbOpenFiles, const RwChar *name,
                  const RwChar *deviceName);                    /* sets up a file system */
const RwChar *_rtGetFileNameFromDeviceName(const RwChar *path); /* the path after its device name */
RwChar *_rtFSBuildFileName(RwChar *buffer, RwInt32 bufferSize, const RwChar *prefix,
                           const RwChar *path, RwChar separator); /* joins a prefix and a path */
RwBool _rtFSFileExists(RtFileSystem *fileSystem, const RwChar *name);
RwBool _rtFSIsEOF(RtFile *file); /* whether at its end */
void _rtFileSystemTriggerCallBack(RtFileSystem *fileSystem, RwInt32 notification);
RwInt32 RtFileSystemSetDeviceName(RtFileSystem *fileSystem, const RwChar *deviceName);
void fn_804799B8(RtFileSystem *fileSystem, RwBool asyncMode); /* sets asyncMode */
RwBool fn_804799C0(RtFileSystem *fileSystem);                 /* gets asyncMode */
void fn_804799C8(RtFile *file); /* completes an asynchronous operation */

/* The file system manager (0x18 bytes) */
typedef struct RtFSManager {
    /* 0x00 */ RtFileSystem *fileSystems;
    /* 0x04 */ RwInt32 maxNbFS; /* 0 for no limit */
    /* 0x08 */ RwInt32 nbFS;
    /* 0x0C */ RwBool isInit;
    /* 0x10 */ RtFSManagerError lastError;
    /* 0x14 */ void (*errorCallBack)(RtFSManagerError error);
} RtFSManager;
CHECK_SIZEOF(RtFSManager, 0x18);

/* the file system manager (inferred) */
RwBool RtFSManagerOpen(RwInt32 maxNbFS);
void fn_80479A80(void);                      /* closes, unregistering every file system */
RwBool _rtFSManagerIsNewFSRegistrable(void); /* whether another one fits */
RwBool RtFSManagerRegister(RtFileSystem *fileSystem);
RtFileSystem *RtFSManagerGetFileSystemFromName(const RwChar *name); /* by name, or NULL */
RwBool _rtFSManagerIsFSNameInUse(const RwChar *name);
RtFile *_rtFSManagerFOpenOnFS(RtFileSystem *fileSystem, const RwChar *name, RtFileAccessFlag mode,
                              RtFileCallBack callBack, void *callBackData); /* opens a file */
RtFile *RtFSManagerFOpen(const RwChar *name, RtFileAccessFlag mode, RtFileCallBack callBack,
                         void *callBackData); /* opens a file by its path */
RtFSManager *_rtGetFSManager(void);
/* by device name, or NULL */
RtFileSystem *_rtGetFileSystemFromDeviceName(const RwChar *deviceName);
/* of a path, or the default */
RtFileSystem *RtFSManagerGetFileSystemFromFileName(const RwChar *path);
void RtFSManagerSetDefaultFileSystem(RtFileSystem *fileSystem);
RtFileSystem *RtFSManagerGetDefaultFileSystem(void);

#ifdef __cplusplus
}
#endif

#endif
