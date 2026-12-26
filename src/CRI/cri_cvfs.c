/* CRI CVFS (cri_cvfs.c, CVFS/GC Ver.2.39): the virtual file system: a table of named devices, one
 * of them the default, and file handles that pair a device's interface with the device's own
 * handle. A file name can begin with the device ("DEV:path").
 *
 * (sic) The functions that take a file name test `dev == NULL` after variousProc, which clears its
 * own dev when there is no device. That does not reach them: their dev is an array, so the test can
 * never be true. cvFsOpen and cvFsGetFileSize compare the array's address with 0. When there is no
 * interface, most of these functions report the error and then read the null interface. */
/* cppcheck-suppress-file nullPointerRedundantCheck ; (sic) see above */
#include <stdio.h>
#include <string.h>

#include "CRI/cvfs.h"
#include "layout_check.h"

#define CVFS_MAX_DEV 32
#define CVFS_MAX_HN 40
#define CVFS_NAME_LEN 0x129

/* A registered device. */
typedef struct {
    CVFS_IF vtbl;   /* 0x00 */
    Char8 dname[9]; /* 0x04 */
} CVF_FS_TBL;

CHECK_SIZEOF(CVF_FS_TBL, 0x10);

/* volatile: cvFsAddDev reads the pointer without using it, here and in the PS2 release. */
const Char8 *const volatile cvfs_build = "\nCVFS/GC Ver.2.39 Build:Feb 28 2005 15:48:34\n";

static CVF_FS_ERRFN cvfs_errfn = NULL;
static void *cvfs_errobj = NULL;
Sint32 cvfs_init_cnt = 0;

static CVS_FS_OBJ cvfs_obj[CVFS_MAX_HN];
static CVF_FS_TBL cvfs_tbl[CVFS_MAX_DEV];
static Char8 cvfs_defdev[9];
static Char8 add_dev_tmp[CVFS_NAME_LEN];

static CVFS_IF addDevice(Char8 *devname, CVF_FS_VTBLFN func);
static CVFS_IF getDevice(const Char8 *devname);
static void toUpperStr(Char8 *src);
static Bool isExistDev(const Char8 *devname, Sint32 len);
static CVFS_IF variousProc(Char8 *dev, Char8 *path, const Char8 *fname);
static void *allocCvFsHn(void);
static void releaseCvFsHn(CVFS cvfs);
static void getDefDev(Char8 *dev);
static Sint32 isNeedDevName(const Char8 *devname);
static void addDevName(const Char8 *devname, Char8 *path);

/* The devices' error callback: calls the user's. */
void cvFsCallUsrErrFn(void *obj, const Char8 *msg, void *hndl) {
    if (cvfs_errfn != NULL) {
        cvfs_errfn(cvfs_errobj, msg, hndl);
    }
}

/* (PS2 0x149EC8) */
void cvFsError(const Char8 *msg) {
    cvFsCallUsrErrFn(&cvfs_errobj, msg, NULL);
}

/* Clears the handles and the devices at the first call. (PS2 0x149EF0) */
void cvFsInit(void) {
    Sint32 i;

    if (cvfs_init_cnt == 0) {
        for (i = 0; i < CVFS_MAX_HN; i++) {
            cvfs_obj[i].vtbl = NULL;
            cvfs_obj[i].obj = NULL;
        }
        for (i = 0; i < CVFS_MAX_DEV; i++) {
            cvfs_tbl[i].dname[0] = '\0';
        }
        memset(cvfs_defdev, 0, sizeof(cvfs_defdev));
        cvfs_defdev[0] = '\0';
    }
    cvfs_init_cnt++;
}

/* Closes the open files and removes the devices when the last user has finished. (PS2 0x149FB8) */
void cvFsFinish(void) {
    Sint32 i;

    if (--cvfs_init_cnt == 0) {
        for (i = 0; i < CVFS_MAX_HN; i++) {
            if (cvfs_obj[i].vtbl != NULL) {
                cvfs_obj[i].vtbl->Close(cvfs_obj[i].obj);
            }
            cvfs_obj[i].vtbl = NULL;
            cvfs_obj[i].obj = NULL;
        }
        for (i = 0; i < CVFS_MAX_DEV; i++) {
            cvfs_tbl[i].dname[0] = '\0';
        }
        memset(cvfs_defdev, 0, sizeof(cvfs_defdev));
        cvfs_defdev[0] = '\0';
    }
}

/* Registers the device whose interface vtblfn returns, and points its error callback at
 * cvFsCallUsrErrFn. init_prm is not used. ADXGC_SetupDvdFs registers "MFS" and "GCD". */
void cvFsAddDev(Char8 *devname, CVF_FS_VTBLFN vtblfn, void *init_prm) {
    CVFS_IF vtbl;

    cvfs_build;
    if (devname == NULL) {
        cvFsError("cvFsAddDev #1:illegal device name");
        return;
    }
    if (vtblfn == NULL) {
        cvFsError("cvFsAddDev #2:illegal I/F func name");
        return;
    }
    vtbl = addDevice(devname, vtblfn);
    if (vtbl == NULL) {
        cvFsError("cvFsAddDev #3:failed added a device");
        return;
    }
    if (vtbl->EntryErrFunc != NULL) {
        vtbl->EntryErrFunc(cvFsCallUsrErrFn, NULL);
    }
}

/* Puts the device into the table unless its name is already there. NULL when the table is full. */
static CVFS_IF addDevice(Char8 *devname, CVF_FS_VTBLFN func) {
    CVFS_IF vtbl;
    Sint32 i;

    toUpperStr(devname);
    vtbl = func();
    if (getDevice(devname) != NULL) {
        return vtbl;
    }
    for (i = 0; i < CVFS_MAX_DEV; i++) {
        if (cvfs_tbl[i].dname[0] == '\0') {
            break;
        }
    }
    if (i == CVFS_MAX_DEV) {
        return NULL;
    }
    cvfs_tbl[i].vtbl = vtbl;
    memcpy(cvfs_tbl[i].dname, devname, strlen(devname) + 1);
    return vtbl;
}

/* Compares only as many characters as devname has: a shorter name finds the first device that
 * begins with it, and an empty name the first entry. */
static CVFS_IF getDevice(const Char8 *devname) {
    Uint32 i;
    Sint32 len;

    len = strlen(devname);
    for (i = 0; i < CVFS_MAX_DEV; i++) {
        if (strncmp(devname, cvfs_tbl[i].dname, len) == 0) {
            return cvfs_tbl[i].vtbl;
        }
    }
    return NULL;
}

static void toUpperStr(Char8 *src) {
    Uint32 i;
    Uint32 len;

    len = strlen(src) + 1;
    for (i = 0; i < len; i++) {
        if (src[i] >= 'a' && src[i] <= 'z') {
            src[i] = src[i] - 0x20;
        }
    }
}

/* (PS2 0x14A320) */
void cvFsDelDev(const Char8 *devname) {
    Uint32 i;
    Sint32 len;

    if (devname == NULL) {
        cvFsError("cvFsDelDev #1:illegal device name");
        return;
    }
    len = strlen(devname);
    for (i = 0; i < CVFS_MAX_DEV; i++) {
        if (strncmp(devname, cvfs_tbl[i].dname, len) == 0) {
            cvfs_tbl[i].dname[0] = '\0';
            return;
        }
    }
}

/* Sets the device for names without a "DEV:" prefix; "GCD" in this game. An empty name means that
 * there is none. */
void cvFsSetDefDev(Char8 *devname) {
    Sint32 len;

    if (devname == NULL) {
        cvFsError("cvFsSetDefDev #1:illegal device name");
        return;
    }
    len = strlen(devname);
    if (len == 0) {
        cvfs_defdev[0] = '\0';
        return;
    }
    toUpperStr(devname);
    if (isExistDev(devname, len) == TRUE) {
        memcpy(cvfs_defdev, devname, len + 1);
    } else {
        cvFsError("cvFsSetDefDev #2:unknown device name");
    }
}

static Bool isExistDev(const Char8 *devname, Sint32 len) {
    Sint32 i;

    for (i = 0; i < CVFS_MAX_DEV; i++) {
        if (strncmp(devname, cvfs_tbl[i].dname, len) == 0) {
            return TRUE;
        }
    }
    return FALSE;
}

/* (PS2 0x14A540) */
Char8 *cvFsGetDefDev(void) {
    return cvfs_defdev;
}

/* Finds the interface for a name that getDevName has split. An empty device name stands for the
 * default device. If the device is unknown, the default device gets the whole name as the path.
 *
 * Matching workaround: `dev = NULL` is inferred. Compilers drop it, so no release shows it, but it
 * explains the test in the callers, and with it dev stays in a register in cvFsOpen and
 * cvFsGetFileSize, as in the original; without it 52 and 71 of their instructions differ. To be
 * looked at again when a build of the library without optimization turns up. */
static CVFS_IF variousProc(Char8 *dev, Char8 *path, const Char8 *fname) {
    CVFS_IF vtbl;

    if (dev[0] == '\0') {
        getDefDev(dev);
        if (dev[0] == '\0') {
            dev = NULL;
            return NULL;
        }
    }
    addDevName(dev, path);
    vtbl = getDevice(dev);
    if (vtbl == NULL) {
        getDefDev(dev);
        vtbl = getDevice(dev);
        if (vtbl == NULL) {
            return NULL;
        }
        strcpy(path, fname);
    }
    return vtbl;
}

/* Opens a file and returns its handle, NULL on error. */
CVFS cvFsOpen(const Char8 *fname, void *prm, CVE_FS_OP op_mode) {
    Char8 dev[CVFS_NAME_LEN];
    Char8 path[CVFS_NAME_LEN];
    CVFS cvfs;

    if (fname == NULL) {
        cvFsError("cvFsOpen #1:illegal file name");
        return NULL;
    }
    getDevName(dev, path, fname);
    if (path[0] == '\0') {
        cvFsError("cvFsOpen #1:illegal file name");
        return NULL;
    }
    cvfs = allocCvFsHn();
    if (cvfs == NULL) {
        cvFsError("cvFsOpen #3:failed handle alloced");
        return NULL;
    }
    cvfs->vtbl = variousProc(dev, path, fname);
    if (dev == NULL) {
        releaseCvFsHn(cvfs);
        cvFsError("cvFsOpen #2:illegal device name");
        return NULL;
    }
    if (cvfs->vtbl == NULL) {
        releaseCvFsHn(cvfs);
        cvFsError("cvFsOpen #4:device not found");
        return NULL;
    }
    if (cvfs->vtbl->Open != NULL) {
        cvfs->obj = cvfs->vtbl->Open(path, prm, op_mode);
    } else {
        releaseCvFsHn(cvfs);
        cvFsError("cvFsOpen #5:vtbl error");
        return NULL;
    }
    if (cvfs->obj == NULL) {
        releaseCvFsHn(cvfs);
        cvFsError("cvFsOpen #6:open failed");
        return NULL;
    }
    return cvfs;
}

/* NULL when all handles are in use. The result is untyped: cvFsOpen has a copy of it in another
 * register, as a conversion leaves one. */
static void *allocCvFsHn(void) {
    Sint32 i;

    for (i = 0; i < CVFS_MAX_HN; i++) {
        if (cvfs_obj[i].obj == NULL) {
            break;
        }
    }
    if (i == CVFS_MAX_HN) {
        return NULL;
    }
    return &cvfs_obj[i];
}

static void releaseCvFsHn(CVFS cvfs) {
    cvfs->obj = NULL;
    cvfs->vtbl = NULL;
}

/* Splits "DEV:path" into the device name, in upper case, and the path. Without a colon there is no
 * device name. A single letter in front of the colon is a drive and stays in the path.
 *
 * Matching workaround: the second loop's counter n. The PS2 release counts with one variable
 * (`fname[j - i] = fn[j]`). Written that way, two instructions of the loop change places in
 * cvFsOpen and cvFsGetFileSize: the compiler moves its pointer to fn[j] on right behind j, and in
 * the original the variable of the output is moved on behind that pointer. To be looked at again
 * when a form with one variable turns up. */
void getDevName(Char8 *dname, Char8 *fname, const Char8 *fn) {
    Sint32 i;
    Sint32 j;
    Sint32 n;

    if (fn == NULL) {
        return;
    }
    for (i = 0; i < CVFS_NAME_LEN; i++) {
        if (fn[i] == ':' || fn[i] == '\0') {
            break;
        }
        dname[i] = fn[i];
    }
    if (fn[i] == '\0') {
        dname[i] = '\0';
        memcpy(fname, dname, strlen(dname) + 1);
        dname[0] = '\0';
        return;
    }
    dname[i] = '\0';
    i++;
    if (i == 2) {
        i = 0;
        dname[0] = '\0';
    }
    for (j = i, n = i; j < CVFS_NAME_LEN; j++, n++) {
        if (fn[j] == '\0') {
            break;
        }
        fname[n - i] = fn[j];
    }
    fname[n - i] = '\0';
    toUpperStr(dname);
}

/* Copies the name of the default device, an empty string if there is none. */
static void getDefDev(Char8 *dev) {
    Sint32 len;

    len = strlen(cvfs_defdev);
    if (cvfs_defdev[0] == '\0') {
        dev[0] = '\0';
    } else {
        memcpy(dev, cvfs_defdev, len + 1);
    }
}

void cvFsClose(CVFS cvfs) {
    if (cvfs == NULL) {
        cvFsError("cvFsClose #1:handle error");
        return;
    }
    if (cvfs->vtbl->Close != NULL) {
        cvfs->vtbl->Close(cvfs->obj);
        releaseCvFsHn(cvfs);
    } else {
        cvFsError("cvFsClose #2:vtbl error");
    }
}

/* The position in sectors. */
Sint32 cvFsTell(CVFS cvfs) {
    Sint32 ret;

    if (cvfs == NULL) {
        cvFsError("cvFsTell #1:handle error");
        return 0;
    }
    if (cvfs->vtbl->Tell != NULL) {
        ret = cvfs->vtbl->Tell(cvfs->obj);
    } else {
        ret = 0;
        cvFsError("cvFsTell #2:vtbl error");
    }
    return ret;
}

/* Moves the position by nsct sectors and returns the new one. */
Sint32 cvFsSeek(CVFS cvfs, Sint32 nsct, CVE_FS_SK sk_mode) {
    Sint32 ret;

    if (cvfs == NULL) {
        cvFsError("cvFsSeek #1:handle error");
        return 0;
    }
    if (cvfs->vtbl->Seek != NULL) {
        ret = cvfs->vtbl->Seek(cvfs->obj, nsct, sk_mode);
    } else {
        ret = 0;
        cvFsError("cvFsSeek #2:vtbl error");
    }
    return ret;
}

/* Starts to read nsct sectors into buf. Returns the number of sectors that the device accepted. */
Sint32 cvFsReqRd(CVFS cvfs, Sint32 nsct, void *buf) {
    Sint32 ret;

    if (cvfs == NULL) {
        cvFsError("cvFsReqRd #1:handle error");
        return 0;
    }
    if (cvfs->vtbl->ReqRd != NULL) {
        ret = cvfs->vtbl->ReqRd(cvfs->obj, nsct, buf);
    } else {
        ret = 0;
        cvFsError("cvFsReqRd #2:vtbl error");
    }
    return ret;
}

/* (PS2 0x14AAF8) */
Sint32 cvFsReqWr(CVFS cvfs, Sint32 nsct, void *buf) {
    Sint32 ret = 0;

    if (cvfs == NULL) {
        cvFsError("cvFsReqWr #1:handle error");
        return 0;
    }
    if (cvfs->vtbl->ReqWr != NULL) {
        ret = cvfs->vtbl->ReqWr(cvfs->obj, nsct, buf);
    } else {
        cvFsError("cvFsReqWr #2:vtbl error");
    }
    return ret;
}

void cvFsStopTr(CVFS cvfs) {
    if (cvfs == NULL) {
        cvFsError("cvFsStopTr #1:handle error");
        return;
    }
    if (cvfs->vtbl->StopTr != NULL) {
        cvfs->vtbl->StopTr(cvfs->obj);
    } else {
        cvFsError("cvFsStopTr #2:vtbl error");
    }
}

/* Runs the server of every device. */
void cvFsExecServer(void) {
    Sint32 i;

    for (i = 0; i < CVFS_MAX_DEV; i++) {
        if (cvfs_tbl[i].vtbl != NULL && cvfs_tbl[i].vtbl->ExecServer != NULL) {
            cvfs_tbl[i].vtbl->ExecServer();
        }
    }
}

/* The state of the file's transfer, one of CVE_FS_ST. */
CVE_FS_ST cvFsGetStat(CVFS cvfs) {
    CVE_FS_ST stat = CVE_FS_ST_ERR;

    if (cvfs == NULL) {
        cvFsError("cvFsGetStat #1:handle error");
        return CVE_FS_ST_ERR;
    }
    if (cvfs->vtbl->GetStat != NULL) {
        stat = cvfs->vtbl->GetStat(cvfs->obj);
    } else {
        cvFsError("cvFsGetStat #2:vtbl error");
    }
    return stat;
}

/* The size of the file in bytes. Like the original, the functions that take a name go on after the
 * message about an unknown device and then read its interface through the null pointer. */
Sint32 cvFsGetFileSize(const Char8 *fname) {
    Char8 dev[CVFS_NAME_LEN];
    Char8 path[CVFS_NAME_LEN];
    CVFS_IF vtbl;

    if (fname == NULL) {
        cvFsError("cvFsGetFileSize #1:illegal file name");
        return 0;
    }
    getDevName(dev, path, fname);
    if (path[0] == '\0') {
        cvFsError("cvFsGetFileSize #1:illegal file name");
        return 0;
    }
    vtbl = variousProc(dev, path, fname);
    if (dev == NULL) {
        cvFsError("cvFsGetFileSize #2:illegal device name");
    }
    if (vtbl == NULL) {
        cvFsError("cvFsGetFileSize #3:device not found");
    }
    if (vtbl->GetFileSize != NULL) {
        return vtbl->GetFileSize(path);
    }
    cvFsError("cvFsGetFileSize #4:vtbl error");
    return 0;
}

/* The size of the file; prm goes to the device. (PS2 0x14AD40) */
Sint32 cvFsGetFileSizeEx(const Char8 *fname, void *prm) {
    Char8 dev[CVFS_NAME_LEN];
    Char8 path[CVFS_NAME_LEN];
    CVFS_IF vtbl;

    if (fname == NULL) {
        cvFsError("cvFsGetFileSizeEx #1:illegal file name");
        return 0;
    }
    getDevName(dev, path, fname);
    if (path[0] == '\0') {
        cvFsError("cvFsGetFileSizeEx #1:illegal file name");
        return 0;
    }
    vtbl = variousProc(dev, path, fname);
    if (dev == NULL) {
        cvFsError("cvFsGetFileSizeEx #2:illegal device name");
    }
    if (vtbl == NULL) {
        cvFsError("cvFsGetFileSizeEx #3:device not found");
    }
    if (vtbl->GetFileSizeEx != NULL) {
        return vtbl->GetFileSizeEx(path, prm);
    }
    cvFsError("cvFsGetFileSizeEx #4:vtbl error");
    return 0;
}

/* (PS2 0x14AE10) */
Sint32 cvFsGetFileSizeByHndl(CVFS cvfs) {
    Sint32 fsize;

    if (cvfs == NULL) {
        cvFsError("cvFsGetFileSizeByHndl #1:illegal file handle");
        return -1;
    }
    fsize = 0x7FFFFFFF;
    if (cvfs->vtbl->OptFn1 != NULL) {
        fsize = cvfs->vtbl->OptFn1(cvfs->obj, CVFS_OPT_GET_FILE_SIZE, 0, 0);
    }
    return fsize;
}

/* The free space of the device devname, or of the default device. (PS2 0x14AE70) */
Sint32 cvFsGetFreeSize(const Char8 *devname) {
    Char8 dev[CVFS_NAME_LEN];
    CVFS_IF vtbl;
    Sint32 ret = 0;
    Sint32 len;
    Sint32 i;

    if (devname == NULL || devname[0] == '\0') {
        getDefDev(dev);
        if (dev[0] == '\0') {
            cvFsError("cvFsGetFreeSize #5:device not found");
            return 0;
        }
    } else {
        memcpy(dev, devname, strlen(devname) + 1);
    }
    len = strlen(dev);
    if (len <= 0) {
        cvFsError("cvFsGetFreeSize #5:device not found");
        return 0;
    }
    for (i = 0; i < CVFS_MAX_DEV; i++) {
        if (strncmp(dev, cvfs_tbl[i].dname, len) == 0) {
            vtbl = cvfs_tbl[i].vtbl;
            if (vtbl == NULL) {
                cvFsError("cvFsGetFreeSize #6:vtbl error");
                return 0;
            }
            if (vtbl->GetFreeSize != NULL) {
                ret = vtbl->GetFreeSize();
            }
        }
    }
    return ret;
}

/* (PS2 0x14AFB0) */
Sint32 cvFsGetSctLen(CVFS cvfs) {
    Sint32 ret = 0;

    if (cvfs == NULL) {
        cvFsError("cvFsGetSctLen #1:handle error");
        return 0;
    }
    if (cvfs->vtbl->GetSctLen != NULL) {
        ret = cvfs->vtbl->GetSctLen(cvfs->obj);
    } else {
        cvFsError("cvFsGetSctLen #2:vtbl error");
    }
    return ret;
}

/* (PS2 0x14B018) */
void cvFsSetSctLen(CVFS cvfs, Sint32 sctlen) {
    if (cvfs == NULL) {
        cvFsError("cvFsSetSctLen #3:handle error");
        return;
    }
    if (cvfs->vtbl->SetSctLen != NULL) {
        cvfs->vtbl->SetSctLen(cvfs->obj, sctlen);
    } else {
        cvFsError("cvFsSetSctLen #4:vtbl error");
    }
}

/* The number of bytes that the running transfer has read. (PS2 0x14B070) */
Sint32 cvFsGetNumTr(CVFS cvfs) {
    Sint32 ret = 0;

    if (cvfs == NULL) {
        cvFsError("cvFsGetNumTr #1:handle error");
        return 0;
    }
    if (cvfs->vtbl->GetNumTr != NULL) {
        ret = cvfs->vtbl->GetNumTr(cvfs->obj);
    } else {
        cvFsError("cvFsGetNumTr #2:vtbl error");
    }
    return ret;
}

/* (PS2 0x14B0D8) */
Sint32 cvFsChangeDir(const Char8 *dirname) {
    Char8 dev[CVFS_NAME_LEN];
    Char8 path[CVFS_NAME_LEN];
    CVFS_IF vtbl;

    if (dirname == NULL) {
        cvFsError("cvFsChangeDir #1:illegal directory name");
        return -1;
    }
    getDevName(dev, path, dirname);
    if (path[0] == '\0') {
        cvFsError("cvFsChangeDir #1:illegal directory name");
        return -1;
    }
    vtbl = variousProc(dev, path, dirname);
    if (dev == NULL) {
        cvFsError("cvFsChangeDir #2:illegal device name");
    }
    if (vtbl == NULL) {
        cvFsError("cvFsChangeDir #3:device not found");
    }
    if (vtbl->ChangeDir != NULL) {
        return vtbl->ChangeDir(path);
    }
    cvFsError("cvFsChangeDir #4:vtbl error");
    return -1;
}

/* (PS2 0x14B198) */
Bool cvFsIsExistFile(const Char8 *fname) {
    Char8 dev[CVFS_NAME_LEN];
    Char8 path[CVFS_NAME_LEN];
    CVFS_IF vtbl;

    getDevName(dev, path, fname);
    if (path[0] == '\0') {
        cvFsError("cvFsIsExistFile #1:illegal file name");
        return FALSE;
    }
    vtbl = variousProc(dev, path, fname);
    if (dev == NULL) {
        cvFsError("cvFsIsExistFile #2:illegal device name");
    }
    if (vtbl == NULL) {
        cvFsError("cvFsIsExistFile #3:device not found");
    }
    if (vtbl->IsExistFile != NULL) {
        return vtbl->IsExistFile(path);
    }
    cvFsError("cvFsIsExistFile #4:vtbl error");
    return FALSE;
}

/* Loads the records of the directory name, at most num, into inf. (sic) The message names
 * cvFsIsExistFile. (PS2 0x14B350) */
Sint32 cvFsLoadDirInfo(const Char8 *name, void *inf, Sint32 num) {
    Char8 dev[CVFS_NAME_LEN];
    Char8 path[CVFS_NAME_LEN];
    CVFS_IF vtbl;
    Sint32 ret = 0;

    getDevName(dev, path, name);
    if (dev[0] == '\0') {
        getDefDev(dev);
        if (dev[0] == '\0') {
            cvFsError("cvFsIsExistFile #2:illegal device name");
            return 0;
        }
    }
    addDevName(dev, path);
    vtbl = getDevice(dev);
    if (vtbl != NULL && vtbl->LoadDirInfo != NULL) {
        ret = vtbl->LoadDirInfo(name, inf, num);
    }
    return ret;
}

/* (PS2 0x14B428) */
Sint32 cvFsGetMaxByteRate(CVFS cvfs) {
    if (cvfs == NULL) {
        cvFsError("cvFsGetMaxByteRate #1:handle error");
        return 0;
    }
    if (cvfs->vtbl->GetMaxByteRate != NULL) {
        return cvfs->vtbl->GetMaxByteRate(cvfs->obj);
    }
    cvFsError("cvFsGetMaxByteRate #2:vtbl error");
    return 0;
}

/* (sic) The two names have only 0x30 bytes each here, although getDevName writes up to
 * CVFS_NAME_LEN. (PS2 0x14B480) */
Sint32 cvFsMakeDir(const Char8 *dirname) {
    Char8 dev[0x30];
    Char8 path[0x30];
    CVFS_IF vtbl;

    if (dirname == NULL) {
        cvFsError("cvFsMakeDir #1:illegal directory name");
        return -1;
    }
    getDevName(dev, path, dirname);
    if (path[0] == '\0') {
        cvFsError("cvFsMakeDir #1:illegal directory name");
        return -1;
    }
    vtbl = variousProc(dev, path, dirname);
    if (dev == NULL) {
        cvFsError("cvFsMakeDir #2:illegal device name");
    }
    if (vtbl == NULL) {
        cvFsError("cvFsMakeDir #3:device not found");
    }
    if (vtbl->MakeDir != NULL) {
        return vtbl->MakeDir(path);
    }
    cvFsError("cvFsMakeDir #4:vtbl error");
    return -1;
}

/* (PS2 0x14B540) */
Sint32 cvFsRemoveDir(const Char8 *dirname) {
    Char8 dev[CVFS_NAME_LEN];
    Char8 path[CVFS_NAME_LEN];
    CVFS_IF vtbl;

    if (dirname == NULL) {
        cvFsError("cvFsRemoveDir #1:illegal directory name");
        return -1;
    }
    getDevName(dev, path, dirname);
    if (path[0] == '\0') {
        cvFsError("cvFsRemoveDir #1:illegal directory name");
        return -1;
    }
    vtbl = variousProc(dev, path, dirname);
    if (dev == NULL) {
        cvFsError("cvFsRemoveDir #2:illegal device name");
    }
    if (vtbl == NULL) {
        cvFsError("cvFsRemoveDir #3:device not found");
    }
    if (vtbl->RemoveDir != NULL) {
        return vtbl->RemoveDir(path);
    }
    cvFsError("cvFsRemoveDir #4:vtbl error");
    return -1;
}

/* (PS2 0x14B600) */
Sint32 cvFsDeleteFile(const Char8 *fname) {
    Char8 dev[CVFS_NAME_LEN];
    Char8 path[CVFS_NAME_LEN];
    CVFS_IF vtbl;

    if (fname == NULL) {
        cvFsError("cvFsDeleteFile #1:illegal file name");
        return -1;
    }
    getDevName(dev, path, fname);
    if (path[0] == '\0') {
        cvFsError("cvFsDeleteFile #1:illegal file name");
        return -1;
    }
    vtbl = variousProc(dev, path, fname);
    if (dev == NULL) {
        cvFsError("cvFsDeleteFile #2:illegal device name");
    }
    if (vtbl == NULL) {
        cvFsError("cvFsDeleteFile #3:device not found");
    }
    if (vtbl->DeleteFile != NULL) {
        return vtbl->DeleteFile(path);
    }
    cvFsError("cvFsDeleteFile #4:vtbl error");
    return -1;
}

/* The name of the device that the file is on. (PS2 0x14B6C0) */
Char8 *cvFsGetDevName(CVFS cvfs) {
    Sint32 i;

    if (cvfs == NULL) {
        cvFsError("cvFsGetDevName #1:vtbl error");
        return NULL;
    }
    for (i = 0; i < CVFS_MAX_DEV; i++) {
        if (cvfs_tbl[i].vtbl == cvfs->vtbl) {
            break;
        }
    }
    /* cppcheck-suppress arrayIndexOutOfBounds ; (sic) no check for a device that is not found */
    return cvfs_tbl[i].dname;
}

/* Sets the user's error callback; ADXGC_SetupDvdFs sets adxgc_err_dvd. */
void cvFsEntryErrFunc(CVF_FS_ERRFN errfn, void *obj) {
    if (errfn == NULL) {
        cvfs_errfn = NULL;
        cvfs_errobj = NULL;
    } else {
        cvfs_errfn = errfn;
        cvfs_errobj = obj;
    }
}

/* (PS2 0x14B770) */
Sint32 cvFsOptFn1(CVFS cvfs, Sint32 p0, Sint32 p1, Sint32 p2) {
    Sint32 ret = 0;

    if (cvfs == NULL) {
        cvFsError("cvFsOptFn1 #1:handle error");
        return 0;
    }
    if (cvfs->vtbl->OptFn1 != NULL) {
        ret = cvfs->vtbl->OptFn1(cvfs->obj, p0, p1, p2);
    } else {
        cvFsError("cvFsOptFn1 #2:vtbl error");
    }
    return ret;
}

/* (PS2 0x14B7D8) */
Sint32 cvFsOptFn2(CVFS cvfs, Sint32 p0, Sint32 p1, Sint32 p2) {
    Sint32 ret = 0;

    if (cvfs == NULL) {
        cvFsError("cvFsOptFn2 #1:handle error");
        return 0;
    }
    if (cvfs->vtbl->OptFn2 != NULL) {
        ret = cvfs->vtbl->OptFn2(cvfs->obj, p0, p1, p2);
    } else {
        cvFsError("cvFsOptFn2 #2:vtbl error");
    }
    return ret;
}

/* Selects the volume whose image is the open file imghn. (PS2 0x14B840) */
Sint32 cvFsSetCurVolume(const Char8 *devname, CVFS imghn) {
    CVFS_IF vtbl;
    CVFS_VOLPRM prm;

    if (devname == NULL) {
        cvFsError("cvFsSetCurVolume #1:illegal device name");
        return -1;
    }
    if (imghn == NULL) {
        cvFsError("cvFsSetCurVolume #2:illegal image handle");
        return -1;
    }
    vtbl = getDevice(devname);
    if (vtbl == NULL) {
        cvFsError("cvFsSetCurVolume #3:device not found");
        return -1;
    }
    memset(&prm, 0, sizeof(prm));
    prm.imghn = imghn;
    if (vtbl->OptFn1 != NULL) {
        return vtbl->OptFn1(&prm, CVFS_OPT_SET_CUR_VOLUME, 0, 0);
    }
    return -1;
}

/* Makes the image in the open file imghn a volume of the device; buf receives its directory.
 * (PS2 0x14B908) */
Sint32 cvFsAddVolumeEx(const Char8 *devname, const Char8 *volname, CVFS imghn, void *buf) {
    CVFS_IF vtbl;
    CVFS_VOLPRM prm;

    if (devname == NULL) {
        cvFsError("cvFsAddVolumeEx #1:illegal device name");
        return -1;
    }
    if (volname == NULL) {
        cvFsError("cvFsAddVolumeEx #2:illegal volume name");
        return -1;
    }
    if (imghn == NULL) {
        cvFsError("cvFsAddVolumeEx #3:illegal image handle");
        return -1;
    }
    vtbl = getDevice(devname);
    if (vtbl == NULL) {
        cvFsError("cvFsAddVolumeEx #3:device not found");
        return -1;
    }
    memset(&prm, 0, sizeof(prm));
    prm.imghn = imghn;
    prm.volname = volname;
    prm.buf = buf;
    if (vtbl->OptFn1 != NULL) {
        return vtbl->OptFn1(&prm, CVFS_OPT_ADD_VOLUME, 0, 0);
    }
    return -1;
}

/* (PS2 0x14BA10) */
Sint32 cvFsDelVolume(const Char8 *devname, const Char8 *volname) {
    CVFS_IF vtbl;
    CVFS_VOLPRM prm;

    if (devname == NULL) {
        cvFsError("cvFsDelVolume #1:illegal device name");
        return -1;
    }
    if (volname == NULL) {
        cvFsError("cvFsDelVolume #2:illegal volume name");
        return -1;
    }
    vtbl = getDevice(devname);
    if (vtbl == NULL) {
        cvFsError("cvFsDelVolume #3:device not found");
        return -1;
    }
    memset(&prm, 0, sizeof(prm));
    prm.volname = volname;
    if (vtbl->OptFn1 != NULL) {
        return vtbl->OptFn1(&prm, CVFS_OPT_DEL_VOLUME, 0, 0);
    }
    return -1;
}

/* Puts the volume's information into inf. (PS2 0x14BAD0) */
Sint32 cvFsGetVolumeInfo(const Char8 *devname, const Char8 *volname, void *inf) {
    CVFS_IF vtbl;
    CVFS_VOLPRM prm;

    if (devname == NULL) {
        cvFsError("cvFsGetVolumeInfo #1:illegal device name");
        return -1;
    }
    if (volname == NULL) {
        cvFsError("cvFsGetVolumeInfo #2:illegal volume name");
        return -1;
    }
    vtbl = getDevice(devname);
    if (vtbl == NULL) {
        cvFsError("cvFsGetVolumeInfo #3:device not found");
        return -1;
    }
    memset(&prm, 0, sizeof(prm));
    prm.volname = volname;
    prm.buf = inf;
    if (vtbl->OptFn1 != NULL) {
        return vtbl->OptFn1(&prm, CVFS_OPT_GET_VOLUME_INFO, 0, 0);
    }
    return -1;
}

/* Sets the volume for names without one. (PS2 0x14BBA0) */
void cvFsSetDefVol(const Char8 *devname, const Char8 *volname) {
    CVFS_IF vtbl;
    CVFS_VOLPRM prm;

    if (devname == NULL) {
        cvFsError("cvFsSetDefVol #1:illegal device name");
        return;
    }
    if (volname == NULL) {
        cvFsError("cvFsSetDefVol #2:illegal volume name");
        return;
    }
    vtbl = getDevice(devname);
    if (vtbl == NULL) {
        cvFsError("cvFsSetDefVol #3:device not found");
        return;
    }
    memset(&prm, 0, sizeof(prm));
    prm.volname = volname;
    if (vtbl->OptFn1 != NULL) {
        vtbl->OptFn1(&prm, CVFS_OPT_SET_DEF_VOLUME, 0, 0);
    }
}

/* Whether the device wants its own name in front of the path. */
static Sint32 isNeedDevName(const Char8 *devname) {
    CVFS_IF vtbl;

    vtbl = getDevice(devname);
    if (vtbl == NULL) {
        return 0;
    }
    if (vtbl->OptFn1 != NULL) {
        return vtbl->OptFn1(NULL, CVFS_OPT_IS_NEED_DEVNAME, 0, 0);
    }
    return 0;
}

/* Puts the device name back in front of the path if the device wants it; neither MFS nor GCD does.
 * Both together have to fit into CVFS_NAME_LEN bytes. */
static void addDevName(const Char8 *devname, Char8 *path) {
    if (devname == NULL) {
        devname = cvFsGetDefDev();
    }
    if (isNeedDevName(devname) == TRUE) {
        strcpy(add_dev_tmp, path);
        sprintf(path, "%s:%s", devname, add_dev_tmp);
    }
}
