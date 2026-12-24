/* CRI GCCI (gcci.c, GCCI Ver.1.09): the device "GCD" of the virtual file system, the disc. Files
 * are read in the background, one request at a time for all handles; gcCiExecServer looks whether
 * it is done.
 *
 * The compiler expanded the static functions, so their names are inferred. */
#include <dolphin/dvd.h>
#include <dolphin/os.h>
#include <string.h>

#include "CRI/cri_xpt.h"
#include "CRI/cvfs.h"
#include "layout_check.h"

#define GCCI_MAX_OBJ 40
#define GCCI_DEF_SCTLEN 0x800
#define GCCI_PATH_LEN 260
#define GCCI_CANCEL_TIMEOUT 2000

typedef struct {
    /* 0x00 */ Sint8 used;
    /* 0x01 */ Sint8 pad01;
    /* 0x02 */ Sint8 stat; /* CVE_FS_ST */
    /* 0x03 */ Sint8 pad03;
    /* 0x04 */ Sint32 pad04;
    /* 0x08 */ Uint8 *buf;
    /* 0x0C */ Sint32 cbstat; /* last DVDGetCommandBlockStatus */
    /* 0x10 */ Sint32 sctlen;
    /* 0x14 */ Sint32 fsize_byte;
    /* 0x18 */ Sint32 fsize_sct;
    /* 0x1C */ Sint32 pos_sct;
    /* 0x20 */ Sint32 numtr; /* bytes transferred by the last request */
    /* 0x24 */ Sint32 rqsct; /* sectors of the last request */
    /* 0x28 */ DVDFileInfo fi;
} GCCI_OBJ;

CHECK_SIZEOF(GCCI_OBJ, 0x64);

typedef GCCI_OBJ *GCCI;

/* Debug information. */
typedef struct {
    /* 0x00 */ Sint32 cbstat; /* last command block status seen */
    /* 0x04 */ Sint8 stat;    /* last handle state set */
    /* 0x05 */ Sint8 pad05[3];
    /* 0x08 */ Sint32 cancel; /* inside DVDCancel */
} GCCI_DEBUG;

CHECK_SIZEOF(GCCI_DEBUG, 0xC);

const Char8 gcg_ci_build_str[] = "\nGCCI Ver.1.09 Build:Feb 28 2005 15:48:31\n";

/* volatile: gcCiGetInterface reads the pointer and writes it back, which the compiler leaves out
 * for other variables. Nothing sets it to the string above. */
const Char8 *volatile gcg_ci_build_ptr;

GCCI_OBJ gcg_ci_obj[GCCI_MAX_OBJ];
CVF_FS_ERRFN gcg_ci_err_func;
void *gcg_ci_err_obj;
GCCI_DEBUG gcg_ci_debug;

void gcCiExecServer(void);

void gcCiEntryErrFunc(CVF_FS_ERRFN func, void *obj);

Sint32 gcCiGetFileSize(const Char8 *fname);

void *gcCiOpen(const Char8 *fname, void *prm, CVE_FS_OP rw);

void gcCiClose(void *hn);

Sint32 gcCiSeek(void *hn, Sint32 nsct, CVE_FS_SK mode);

Sint32 gcCiTell(void *hn);

Sint32 gcCiReqRd(void *hn, Sint32 nsct, void *buf);

void gcCiStopTr(void *hn);

CVE_FS_ST gcCiGetStat(void *hn);

Sint32 gcCiGetSctLen(void *hn);

void gcCiSetSctLen(void *hn, Sint32 sctlen);

Sint32 gcCiGetNumTr(void *hn);

CVS_FS_IF gcg_ci_vtbl = {
    gcCiExecServer,   /* ExecServer */
    gcCiEntryErrFunc, /* EntryErrFunc */
    gcCiGetFileSize,  /* GetFileSize */
    NULL,             /* GetFreeSize */
    gcCiOpen,         /* Open */
    gcCiClose,        /* Close */
    gcCiSeek,         /* Seek */
    gcCiTell,         /* Tell */
    gcCiReqRd,        /* ReqRd */
    NULL,             /* ReqWr */
    gcCiStopTr,       /* StopTr */
    gcCiGetStat,      /* GetStat */
    gcCiGetSctLen,    /* GetSctLen */
    gcCiSetSctLen,    /* SetSctLen */
    gcCiGetNumTr,     /* GetNumTr */
};

static void gcci_MakePath(Char8 *path, const Char8 *fname);

static void gcci_ExecServer(GCCI tbl);

static void gcci_ExecOne(GCCI ci);

static Sint32 gcci_IsBusy(GCCI tbl);

static GCCI gcci_GetFreeHn(void);

void gcci_rd_cbfn(Sint32 result, DVDFileInfo *fi);

static Sint32 gcci_IsCmdDone(GCCI gcci);

static Sint32 gcci_IsIdle(GCCI gcci);

static void gcci_CallErr(const Char8 *msg, void *hn);

/* Returns the GCD device's CVS_FS_IF table and resets the device state. */
CVFS_IF gcCiGetInterface(void) {
    gcg_ci_build_ptr = gcg_ci_build_ptr;
    memset(gcg_ci_root_dir, 0, sizeof(gcg_ci_root_dir));
    gcg_ci_err_func = NULL;
    gcg_ci_err_obj = NULL;
    memset(&gcg_ci_debug, 0, sizeof(gcg_ci_debug));
    return &gcg_ci_vtbl;
}

/* Device server: completes, cancels or fails every reading handle by its command status. */
void gcCiExecServer(void) {
    Sint32 i;

    for (i = 0; i < GCCI_MAX_OBJ; i++) {
        gcci_ExecOne(&gcg_ci_obj[i]);
    }
}

/* Installs the device error callback. */
void gcCiEntryErrFunc(CVF_FS_ERRFN func, void *obj) {
    gcg_ci_err_func = func;
    gcg_ci_err_obj = obj;
}

/* File size in bytes via a temporary open/close (capped at 0x7FFFFFFF). */
Sint32 gcCiGetFileSize(const Char8 *fname) {
    Char8 path[GCCI_PATH_LEN];
    DVDFileInfo fi;
    Uint32 len;

    if (fname == NULL) {
        gcci_CallErr("E0092901:fname is null.(gcCiGetFileSize)", NULL);
        return 0;
    }
    gcci_MakePath(path, fname);
    if (DVDOpen(path, &fi) == 0) {
        gcci_CallErr("E0040201:can't open a file.(gcCiGetFileSize)", NULL);
        return 0;
    }
    len = fi.length;
    if (len & 0x80000000) {
        len = 0x7FFFFFFF;
    }
    if (DVDClose(&fi) == 0) {
        gcci_CallErr("E0040202:can't close a file.(gcCiGetFileSize)", NULL);
        return 0;
    }
    return len;
}

/* Opens root directory + fname into a free handle; read-only (rw must be CVE_FS_OP_READ). */
void *gcCiOpen(const Char8 *fname, void *prm, CVE_FS_OP rw) {
    Char8 path[GCCI_PATH_LEN];
    GCCI gcci;
    Uint32 len;

    if (fname == NULL) {
        gcci_CallErr("E0092908:fname is null.(gcCiOpen)", NULL);
        return NULL;
    }
    if (rw != CVE_FS_OP_READ) {
        gcci_CallErr("E0092909:rw is illigal.(gcCiOpen)", NULL);
        return NULL;
    }
    gcci = gcci_GetFreeHn();
    if (gcci == NULL) {
        gcci_CallErr("E0092910:not enough handle resource.(gcCiOpen)", NULL);
        return NULL;
    }
    gcci_MakePath(path, fname);
    if (DVDOpen(path, &gcci->fi) == 0) {
        gcci_CallErr("E0092911:DVDOpen fail.(gcCiOpen)", NULL);
        memset(gcci, 0, sizeof(GCCI_OBJ));
        return NULL;
    }
    gcci->sctlen = GCCI_DEF_SCTLEN;
    /* Sizes are signed; cap the byte length at 0x7FFFFFFF. */
    len = gcci->fi.length;
    if (len & 0x80000000) {
        len = 0x7FFFFFFF;
    }
    gcci->fsize_byte = len;
    /* Round up to whole sectors. */
    gcci->fsize_sct = (gcci->fsize_byte + (gcci->sctlen - 1)) / gcci->sctlen;
    gcci->pos_sct = 0;
    gcci->buf = NULL;
    gcci->rqsct = 0;
    gcci->numtr = 0;
    gcci->stat = CVE_FS_ST_IDLE;
    gcci->used = 1;
    return gcci;
}

/* Root directory + file name, with '\' converted to '/'. */
static void gcci_MakePath(Char8 *path, const Char8 *fname) {
    Uint32 len;
    Uint32 i;

    strcpy(path, gcg_ci_root_dir);
    strcat(path, fname);
    len = strlen(path);
    for (i = 0; i < len; i++) {
        if (path[i] == '\\') {
            path[i] = '/';
        }
    }
}

void gcCiClose(void *hn) {
    GCCI gcci = hn;

    if (gcci == NULL) {
        return;
    }
    gcCiStopTr(hn);
    DVDClose(&gcci->fi);
    gcci->used = 0;
    memset(gcci, 0, sizeof(GCCI_OBJ));
}

/* Seeks in sectors, clamped to 0..file size. */
Sint32 gcCiSeek(void *hn, Sint32 nsct, CVE_FS_SK mode) {
    GCCI gcci = hn;
    Sint32 max;

    if (gcci == NULL) {
        gcci_CallErr("E0092912:handl is null.", NULL);
        return 0;
    }
    if (mode == CVE_FS_SK_SET) {
        gcci->pos_sct = nsct;
    } else if (mode == CVE_FS_SK_END) {
        gcci->pos_sct = gcci->fsize_sct + nsct;
    } else if (mode == CVE_FS_SK_CUR) {
        gcci->pos_sct += nsct;
    }
    max = gcci->fsize_sct;
    if (gcci->pos_sct < max) {
        max = gcci->pos_sct;
    }
    gcci->pos_sct = max;
    gcci->pos_sct = (gcci->pos_sct > 0) ? gcci->pos_sct : 0;
    return gcci->pos_sct;
}

/* Current position in sectors. */
Sint32 gcCiTell(void *hn) {
    GCCI gcci = hn;

    if (gcci == NULL) {
        gcci_CallErr("E0092912:handl is null.", NULL);
        return 0;
    }
    return gcci->pos_sct;
}

/* Starts a read of nsct sectors at the current position into buf; refused (0) while any handle
 * is reading. Returns the sectors requested.
 */
Sint32 gcCiReqRd(void *hn, Sint32 nsct, void *buf) {
    GCCI gcci = hn;
    Sint32 ofst;
    Sint32 nbyte;
    Sint32 ret;

    if (gcci == NULL) {
        gcci_CallErr("E0092912:handl is null.", NULL);
        return 0;
    }
    if (nsct < 0) {
        gcci_CallErr("E0092913:nsct < 0.(gcCiReqRd)", gcci);
        return 0;
    }
    if (buf == NULL) {
        gcci_CallErr("E0092914:buf is null.(gcCiReqRd)", gcci);
        return 0;
    }
    if (!gcci_IsIdle(gcci)) {
        return 0;
    }
    if (!gcci_IsCmdDone(gcci)) {
        return 0;
    }
    if (gcci_IsBusy(gcg_ci_obj)) {
        return 0;
    }
    if (nsct == 0) {
        gcci->stat = CVE_FS_ST_COMPLETE;
        gcg_ci_debug.stat = CVE_FS_ST_COMPLETE;
        return 0;
    }
    gcci->numtr = 0;
    gcci->buf = buf;
    gcci->rqsct = nsct;
    gcci_ExecServer(gcg_ci_obj);
    ofst = gcci->pos_sct * gcci->sctlen;
    nbyte = gcci->rqsct * gcci->sctlen;
    if (ofst + nbyte > gcci->fsize_byte) {
        nbyte = gcci->fsize_byte - ofst;
        if (nbyte < 0) {
            gcci->stat = CVE_FS_ST_COMPLETE;
            gcg_ci_debug.stat = CVE_FS_ST_COMPLETE;
            return nsct;
        }
    }
    /* DVD transfers are whole 32-byte units. */
    nbyte = (nbyte + 31) & ~31;
    DCInvalidateRange(buf, nbyte);
    if (gcg_ci_rdmode.mode == 0) {
        ret = DVDReadAsyncPrio(&gcci->fi, buf, nbyte, ofst, gcci_rd_cbfn, 2);
    } else {
        ret = DVDReadPrio(&gcci->fi, buf, nbyte, ofst, 2);
    }
    if (ret == 0) {
        return 0;
    }
    gcci->stat = CVE_FS_ST_TRANS;
    gcg_ci_debug.stat = CVE_FS_ST_TRANS;
    return gcci->rqsct;
}

/* Finishes the reads of the table that completed. */
static void gcci_ExecServer(GCCI tbl) {
    Sint32 i;

    for (i = 0; i < GCCI_MAX_OBJ; i++) {
        gcci_ExecOne(&tbl[i]);
    }
}

/* Finishes one handle's read when its DVD command completed. */
static void gcci_ExecOne(GCCI ci) {
    Uint32 over;
    Sint32 nbyte;
    Uint8 *p;

    if (ci->used == 1 && ci->stat == CVE_FS_ST_TRANS) {
        ci->cbstat = DVDGetCommandBlockStatus(&ci->fi.cb);
        gcg_ci_debug.cbstat = ci->cbstat;
        switch (ci->cbstat) {
        case DVD_STATE_FATAL_ERROR:
            ci->stat = CVE_FS_ST_ERR;
            gcg_ci_debug.stat = CVE_FS_ST_ERR;
            break;
        case DVD_STATE_END:
            nbyte = ci->rqsct * ci->sctlen;
            DCInvalidateRange(ci->buf, nbyte);
            ci->numtr = nbyte;
            ci->pos_sct += ci->rqsct;
            /* Zero the part of the last sector past the end of the file. */
            if (ci->pos_sct * ci->sctlen > ci->fsize_byte) {
                over = ci->pos_sct * ci->sctlen - ci->fsize_byte;
                p = ci->buf + ci->numtr - over;
                memset(p, 0, over);
                DCStoreRange(p, over);
            }
            ci->stat = CVE_FS_ST_COMPLETE;
            gcg_ci_debug.stat = CVE_FS_ST_COMPLETE;
            break;
        case DVD_STATE_CANCELED:
            nbyte = DVDGetTransferredSize(&ci->fi);
            DCInvalidateRange(ci->buf, nbyte);
            ci->numtr = ci->sctlen * (nbyte / ci->sctlen);
            ci->pos_sct += nbyte / ci->sctlen;
            ci->stat = CVE_FS_ST_IDLE;
            gcg_ci_debug.stat = CVE_FS_ST_IDLE;
            break;
        }
    }
}

/* A handle of the table has a read in flight. */
static Sint32 gcci_IsBusy(GCCI tbl) {
    Sint32 i;

    for (i = 0; i < GCCI_MAX_OBJ; i++) {
        if (tbl[i].used == 1 && tbl[i].stat == CVE_FS_ST_TRANS) {
            return 1;
        }
    }
    return 0;
}

/* First unused slot of the handle table, NULL when full. */
static GCCI gcci_GetFreeHn(void) {
    GCCI gcci = NULL;
    Sint32 i;

    for (i = 0; i < GCCI_MAX_OBJ; i++) {
        if (gcg_ci_obj[i].used == 0) {
            gcci = &gcg_ci_obj[i];
            break;
        }
    }
    return gcci;
}

/* Cancels a read in flight: DVDCancel is synchronous (it may sleep until the drive reports a final
 * state, with no timeout of its own); the polling loop that follows waits up to 2 s for the
 * command block to finish. */
void gcCiStopTr(void *hn) {
    GCCI gcci = hn;
    Sint32 ret;
    Uint32 t0;
    Uint32 t;
    Uint32 dt;

    if (gcci == NULL) {
        gcci_CallErr("E0092912:handl is null.", NULL);
        return;
    }
    if (gcci->stat == CVE_FS_ST_COMPLETE || gcci->stat == CVE_FS_ST_IDLE) {
        return;
    }
    DVDGetCommandBlockStatus(&gcci->fi.cb);
    DVDGetDriveStatus();
    gcg_ci_debug.cancel = 1;
    ret = DVDCancel(&gcci->fi.cb);
    gcg_ci_debug.cancel = 0;
    if (ret < 0) {
        gcci_CallErr("E0092917:DVDCancel failed.", gcci);
        return;
    }
    t0 = OSTicksToMilliseconds(OSGetTick());
    while (!gcci_IsCmdDone(gcci)) {
        gcci->cbstat = DVDGetCommandBlockStatus(&gcci->fi.cb);
        gcg_ci_debug.cbstat = gcci->cbstat;
        t = OSTicksToMilliseconds(OSGetTick());
        /* Elapsed time across a tick counter wrap. */
        dt = (t >= t0) ? (t - t0) : (0xFFFFFFFF - t0 + t);
        if (dt > GCCI_CANCEL_TIMEOUT) {
            gcci_CallErr("E0092918:DVDCancel time out.", gcci);
            break;
        }
    }
    gcci->stat = CVE_FS_ST_IDLE;
    gcg_ci_debug.stat = CVE_FS_ST_IDLE;
    DVDGetCommandBlockStatus(&gcci->fi.cb);
    DVDGetDriveStatus();
}

/* The state of the last request. */
CVE_FS_ST gcCiGetStat(void *hn) {
    GCCI gcci = hn;

    if (gcci == NULL) {
        gcci_CallErr("E0092912:handl is null.", NULL);
        return CVE_FS_ST_IDLE;
    }
    return (CVE_FS_ST)gcci->stat;
}

/* Sector length in bytes (0x800 by default). */
Sint32 gcCiGetSctLen(void *hn) {
    GCCI gcci = hn;

    if (gcci == NULL) {
        gcci_CallErr("E0040301:handl is null.", NULL);
        return 0;
    }
    return gcci->sctlen;
}

/* Changes the sector length and rescales the file size, position and transfer count. */
void gcCiSetSctLen(void *hn, Sint32 sctlen) {
    GCCI gcci = hn;
    Sint32 pos_byte;

    if (gcci == NULL) {
        gcci_CallErr("E0040302:handl is null.", NULL);
        return;
    }
    /* Original quirk: this checks the old sector length, not the new `sctlen` argument. */
    if (gcci->sctlen % 32 != 0) {
        gcci_CallErr("E0040303:invalidate size.", NULL);
        return;
    }
    pos_byte = gcci->pos_sct * gcci->sctlen;
    gcci->sctlen = sctlen;
    /* Round up to whole sectors. */
    gcci->fsize_sct = (gcci->fsize_byte + (gcci->sctlen - 1)) / gcci->sctlen;
    gcci->pos_sct = pos_byte / gcci->sctlen;
    gcci->numtr = gcci->rqsct * sctlen;
}

/* Bytes transferred by the last read request. */
Sint32 gcCiGetNumTr(void *hn) {
    GCCI gcci = hn;

    if (gcci == NULL) {
        gcci_CallErr("E0092912:handl is null.", NULL);
        return 0;
    }
    return gcci->numtr;
}

/* DVDReadAsyncPrio completion callback: the server polls the command block status instead. */
void gcci_rd_cbfn(Sint32 result, DVDFileInfo *fi) {}

/* The last DVD command finished (done or cancelled). */
static Sint32 gcci_IsCmdDone(GCCI gcci) {
    Sint32 done = 0;

    if (gcci->cbstat == DVD_STATE_END || gcci->cbstat == DVD_STATE_CANCELED) {
        done = 1;
    }
    return done;
}

/* The handle is not reading. */
static Sint32 gcci_IsIdle(GCCI gcci) {
    Sint32 idle = 0;

    if (gcci->stat == CVE_FS_ST_COMPLETE || gcci->stat == CVE_FS_ST_IDLE) {
        idle = 1;
    }
    return idle;
}

/* Reports an error to the CVFS error callback with the offending handle. */
static void gcci_CallErr(const Char8 *msg, void *hn) {
    if (gcg_ci_err_func != NULL) {
        gcg_ci_err_func(gcg_ci_err_obj, msg, hn);
    }
}
