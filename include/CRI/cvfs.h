#ifndef CRI_CVFS_H
#define CRI_CVFS_H

/* CRI CVFS, the virtual file system (cri_cvfs.c), and the interface of its devices (gcci.c,
 * mfci.c). */
#include "CRI/cri_xpt.h"
#include "layout_check.h"

typedef void (*CVF_FS_ERRFN)(void *err_obj, const Char8 *msg, void *obj);

/* State of a file's transfer. */
typedef enum {
    CVE_FS_ST_IDLE = 0,
    CVE_FS_ST_COMPLETE = 1,
    CVE_FS_ST_TRANS = 2,
    CVE_FS_ST_ERR = 3,
    CVE_FS_ST_NUM = 4
} CVE_FS_ST;

typedef enum { CVE_FS_OP_READ = 0, CVE_FS_OP_WRITE = 1, CVE_FS_OP_NUM = 2 } CVE_FS_OP;

/* What a position is relative to. */
typedef enum {
    CVE_FS_SK_SET = 0,
    CVE_FS_SK_CUR = 1,
    CVE_FS_SK_END = 2,
    CVE_FS_SK_NUM = 3
} CVE_FS_SK;

/* A device's interface: every device (mfci.c, gcci.c) fills one, and cri_cvfs.c calls through it.
 * The members are named after the cvFs functions that call them. */
typedef struct _vfs_vtbl {
    void (*ExecServer)(void);                                        /* 0x00 */
    void (*EntryErrFunc)(CVF_FS_ERRFN errfn, void *obj);             /* 0x04 */
    Sint32 (*GetFileSize)(const Char8 *fname);                       /* 0x08 */
    Sint32 (*GetFreeSize)(void);                                     /* 0x0C */
    void *(*Open)(const Char8 *fname, void *prm, CVE_FS_OP rw);      /* 0x10 */
    void (*Close)(void *obj);                                        /* 0x14 */
    Sint32 (*Seek)(void *obj, Sint32 nsct, CVE_FS_SK mode);          /* 0x18 */
    Sint32 (*Tell)(void *obj);                                       /* 0x1C */
    Sint32 (*ReqRd)(void *obj, Sint32 nsct, void *buf);              /* 0x20 */
    Sint32 (*ReqWr)(void *obj, Sint32 nsct, void *buf);              /* 0x24 */
    void (*StopTr)(void *obj);                                       /* 0x28 */
    CVE_FS_ST (*GetStat)(void *obj);                                 /* 0x2C */
    Sint32 (*GetSctLen)(void *obj);                                  /* 0x30 */
    void (*SetSctLen)(void *obj, Sint32 sctlen);                     /* 0x34 */
    Sint32 (*GetNumTr)(void *obj);                                   /* 0x38 */
    Sint32 (*ChangeDir)(const Char8 *dirname);                       /* 0x3C */
    Bool (*IsExistFile)(const Char8 *fname);                         /* 0x40 */
    Sint32 (*GetNumFiles)(void);                                     /* 0x44 */
    Sint32 (*LoadDirInfo)(const Char8 *name, void *inf, Sint32 num); /* 0x48 */
    Sint32 (*GetMaxByteRate)(void *obj);                             /* 0x4C */
    Sint32 (*MakeDir)(const Char8 *dirname);                         /* 0x50 */
    Sint32 (*RemoveDir)(const Char8 *dirname);                       /* 0x54 */
    Sint32 (*DeleteFile)(const Char8 *fname);                        /* 0x58 */
    Sint32 (*GetFileSizeEx)(const Char8 *fname, void *prm);          /* 0x5C */
    Sint32 (*OptFn1)(void *obj, Sint32 p0, Sint32 p1, Sint32 p2);    /* 0x60 */
    Sint32 (*OptFn2)(void *obj, Sint32 p0, Sint32 p1, Sint32 p2);    /* 0x64 */
} CVS_FS_IF;
CHECK_SIZEOF(CVS_FS_IF, 0x68);

typedef CVS_FS_IF *CVFS_IF;
typedef CVFS_IF (*CVF_FS_VTBLFN)(void);

/* An open file. */
typedef struct {
    CVFS_IF vtbl; /* 0x00 */
    void *obj;    /* 0x04 the device's own handle */
} CVS_FS_OBJ;
CHECK_SIZEOF(CVS_FS_OBJ, 0x8);

typedef CVS_FS_OBJ *CVFS;

/* The option functions' ids that cri_cvfs.c uses (names inferred). The first five get a CVFS_VOLPRM
 * in place of the device's handle. */
#define CVFS_OPT_SET_CUR_VOLUME 1
#define CVFS_OPT_ADD_VOLUME 2
#define CVFS_OPT_DEL_VOLUME 3
#define CVFS_OPT_GET_VOLUME_INFO 5
#define CVFS_OPT_SET_DEF_VOLUME 6
#define CVFS_OPT_IS_NEED_DEVNAME 100
#define CVFS_OPT_GET_FILE_SIZE 300

/* The volume that an option function works on (record and member names inferred). The ROFS driver
 * in an unstripped PS2 binary of Sonic Heroes shows what the members are. */
typedef struct {
    CVFS imghn;           /* 0x00 the open file with the volume's image */
    const Char8 *volname; /* 0x04 */
    void *buf;     /* 0x08 for the directory of a new volume, or for the volume's information */
    Sint32 x0c[2]; /* 0x0C */
} CVFS_VOLPRM;
CHECK_SIZEOF(CVFS_VOLPRM, 0x14);

/* How gcci.c reads: 0 in the background (DVDReadAsyncPrio), otherwise it waits (DVDReadPrio).
 *
 * Matching workaround: a structure instead of a number. The variable's zero stands in .data, here
 * as in Resident Evil 4 and Mortal Kombat: Deception, and there the compiler puts only structures,
 * unions and arrays that are set to 0 (ADXM_TPRM of adx_mgc.c, for one); a number goes to .bss. To
 * be looked at again when the variable's original type turns up. */
typedef struct {
    Sint32 mode; /* 0x00 */
} GCCI_RDMODE;
CHECK_SIZEOF(GCCI_RDMODE, 0x4);

#ifdef __cplusplus
extern "C" {
#endif

/* cri_cvfs.c */
void cvFsCallUsrErrFn(void *obj, const Char8 *msg, void *hndl);
void cvFsError(const Char8 *msg);
void cvFsInit(void);
void cvFsFinish(void);
void cvFsAddDev(Char8 *devname, CVF_FS_VTBLFN vtblfn, void *init_prm);
void cvFsDelDev(const Char8 *devname);
void cvFsSetDefDev(Char8 *devname);
Char8 *cvFsGetDefDev(void);
CVFS cvFsOpen(const Char8 *fname, void *prm, CVE_FS_OP op_mode);
void getDevName(Char8 *dname, Char8 *fname, const Char8 *fn);
void cvFsClose(CVFS cvfs);
Sint32 cvFsTell(CVFS cvfs);
Sint32 cvFsSeek(CVFS cvfs, Sint32 nsct, CVE_FS_SK sk_mode);
Sint32 cvFsReqRd(CVFS cvfs, Sint32 nsct, void *buf);
Sint32 cvFsReqWr(CVFS cvfs, Sint32 nsct, void *buf);
void cvFsStopTr(CVFS cvfs);
void cvFsExecServer(void);
CVE_FS_ST cvFsGetStat(CVFS cvfs);
Sint32 cvFsGetFileSize(const Char8 *fname);
Sint32 cvFsGetFileSizeEx(const Char8 *fname, void *prm);
Sint32 cvFsGetFileSizeByHndl(CVFS cvfs);
Sint32 cvFsGetFreeSize(const Char8 *devname);
Sint32 cvFsGetSctLen(CVFS cvfs);
void cvFsSetSctLen(CVFS cvfs, Sint32 sctlen);
Sint32 cvFsGetNumTr(CVFS cvfs);
Sint32 cvFsChangeDir(const Char8 *dirname);
Bool cvFsIsExistFile(const Char8 *fname);
Sint32 cvFsLoadDirInfo(const Char8 *name, void *inf, Sint32 num);
Sint32 cvFsGetMaxByteRate(CVFS cvfs);
Sint32 cvFsMakeDir(const Char8 *dirname);
Sint32 cvFsRemoveDir(const Char8 *dirname);
Sint32 cvFsDeleteFile(const Char8 *fname);
Char8 *cvFsGetDevName(CVFS cvfs);
void cvFsEntryErrFunc(CVF_FS_ERRFN errfn, void *obj);
Sint32 cvFsOptFn1(CVFS cvfs, Sint32 p0, Sint32 p1, Sint32 p2);
Sint32 cvFsOptFn2(CVFS cvfs, Sint32 p0, Sint32 p1, Sint32 p2);
Sint32 cvFsSetCurVolume(const Char8 *devname, CVFS imghn);
Sint32 cvFsAddVolumeEx(const Char8 *devname, const Char8 *volname, CVFS imghn, void *buf);
Sint32 cvFsDelVolume(const Char8 *devname, const Char8 *volname);
Sint32 cvFsGetVolumeInfo(const Char8 *devname, const Char8 *volname, void *inf);
void cvFsSetDefVol(const Char8 *devname, const Char8 *volname);

/* device interfaces: mfci.c (memory files), gcci.c (DVD) */
CVFS_IF mfCiGetInterface(void);
CVFS_IF gcCiGetInterface(void);
void gcCiSetRdMode(void *obj, Sint32 a, Sint32 b, Sint32 mode);

/* gcci_sub.c: DVD read mode and the root directory of GCD-device file names (gcci.c) */
extern GCCI_RDMODE gcg_ci_rdmode;
extern Char8 gcg_ci_root_dir[256];

#ifdef __cplusplus
}
#endif

#endif
