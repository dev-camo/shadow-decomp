/* CRI MFCI (mfci.c, MFCI/GC Ver.1.10): the device "MFS" of the virtual file system, the memory. A
 * file name gives the address and the size of the data ("%08x.%08x"), and reading is a memcpy. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "CRI/cri_xpt.h"
#include "CRI/cvfs.h"
#include "CRI/svm.h"
#include "layout_check.h"

#define MFCI_MAX_OBJ 40
#define MFCI_DEF_SCTLEN 0x800
#define MFCI_FNAME_LEN 17

typedef struct {
    /* 0x00 */ Sint8 used;
    /* 0x01 */ Sint8 stat; /* CVE_FS_ST */
    /* 0x02 */ Uint8 pad02[2];
    /* 0x04 */ Sint32 sctlen;
    /* 0x08 */ Sint32 fsize_byte;
    /* 0x0C */ Sint32 fsize_sct;
    /* 0x10 */ Sint32 pos_sct;
    /* 0x14 */ Sint32 numtr; /* bytes transferred by the last request */
    /* 0x18 */ Sint32 rqsct; /* sectors of the last request */
    /* 0x1C */ Char8 fname[20];
    /* 0x30 */ Sint32 rd_ofst;
    /* 0x34 */ Sint32 rd_nbyte;
} MFCI_OBJ;

CHECK_SIZEOF(MFCI_OBJ, 0x38);

typedef MFCI_OBJ *MFCI;

/* volatile: mfCiGetInterface loads this pointer and discards it, here and in the PS2 release. */
const Char8 *const volatile mfci_build = "\nMFCI/GC Ver.1.10 Build:Feb 28 2005 15:49:14\n";

CVF_FS_ERRFN mfci_err_func = NULL;
void *mfci_err_obj = NULL;

void mfCiExecServer(void);

void mfCiEntryErrFunc(CVF_FS_ERRFN func, void *obj);

Sint32 mfCiGetFileSize(const Char8 *fname);

void *mfCiOpen(const Char8 *fname, void *prm, CVE_FS_OP rw);

void mfCiClose(void *hn);

Sint32 mfCiSeek(void *hn, Sint32 nsct, CVE_FS_SK mode);

Sint32 mfCiTell(void *hn);

Sint32 mfCiReqRd(void *hn, Sint32 nsct, void *buf);

void mfCiStopTr(void *hn);

CVE_FS_ST mfCiGetStat(void *hn);

Sint32 mfCiGetSctLen(void *hn);

void mfCiSetSctLen(void *hn, Sint32 sctlen);

Sint32 mfCiGetNumTr(void *hn);

Sint32 mfCiOptFn1(void *hn, Sint32 fnid, Sint32 a, Sint32 b);

CVS_FS_IF mfci_vtbl = {
    mfCiExecServer,   /* ExecServer */
    mfCiEntryErrFunc, /* EntryErrFunc */
    mfCiGetFileSize,  /* GetFileSize */
    NULL,             /* GetFreeSize */
    mfCiOpen,         /* Open */
    mfCiClose,        /* Close */
    mfCiSeek,         /* Seek */
    mfCiTell,         /* Tell */
    mfCiReqRd,        /* ReqRd */
    NULL,             /* ReqWr */
    mfCiStopTr,       /* StopTr */
    mfCiGetStat,      /* GetStat */
    mfCiGetSctLen,    /* GetSctLen */
    mfCiSetSctLen,    /* SetSctLen */
    mfCiGetNumTr,     /* GetNumTr */
    NULL,             /* ChangeDir */
    NULL,             /* IsExistFile */
    NULL,             /* GetNumFiles */
    NULL,             /* LoadDirInfo */
    NULL,             /* GetMaxByteRate */
    NULL,             /* MakeDir */
    NULL,             /* RemoveDir */
    NULL,             /* DeleteFile */
    NULL,             /* GetFileSizeEx */
    mfCiOptFn1,       /* OptFn1 */
};

MFCI_OBJ mfci_obj[MFCI_MAX_OBJ];
Char8 mfci_err_str[300];

void mfCrsLock(void) {
    SVM_Lock();
}

void mfCrsUnlock(void) {
    SVM_Unlock();
}

/* Returns the MFS device's CVS_FS_IF table. */
CVFS_IF mfCiGetInterface(void) {
    mfci_build;
    return &mfci_vtbl;
}

/* Reports an error to the CVFS error callback with the offending handle. */
void mfci_call_errfn(void *hn, const Char8 *msg) {
    if (mfci_err_func != NULL) {
        mfci_err_func(mfci_err_obj, msg, hn);
    }
}

Uint32 mfci_strtoul(const Char8 *str, Char8 **endptr, Sint32 base) {
    return strtoul(str, endptr, base);
}

/* "%08x.%08x": memory address and size of the file. */
Uint32 mfci_get_adr_size(const Char8 *fname, Uint32 *size) {
    Char8 *p;
    Uint32 adr;

    if (strlen(fname) != MFCI_FNAME_LEN) {
        sprintf(mfci_err_str, "E01100308:length of '%s' is not 17 bytes.(mfci_get_adr_size)",
                fname);
        mfci_call_errfn(NULL, mfci_err_str);
    }
    if (fname[8] != '.') {
        sprintf(mfci_err_str, "E01100309:illegal file name format '%s'(mfci_get_adr_size)", fname);
        mfci_call_errfn(NULL, mfci_err_str);
    }
    p = (Char8 *)fname;
    adr = mfci_strtoul(p, &p, 16);
    if (*p != '\0') {
        p++;
    }
    if (size != NULL) {
        *size = mfci_strtoul(p, &p, 16);
    }
    return adr;
}

/* Nothing to do: reads complete in mfCiReqRd. */
void mfCiExecHndl(MFCI mfci) {}

void mfCiExecServer(void) {
    Sint32 i;

    for (i = 0; i < MFCI_MAX_OBJ; i++) {
        if (mfci_obj[i].used != 0) {
            mfCiExecHndl(&mfci_obj[i]);
        }
    }
}

/* Installs the device error callback. */
void mfCiEntryErrFunc(CVF_FS_ERRFN func, void *obj) {
    mfci_err_func = func;
    mfci_err_obj = obj;
}

/* The size part of the address.size name. */
Sint32 mfCiGetFileSize(const Char8 *fname) {
    Uint32 size;

    mfci_get_adr_size(fname, &size);
    return size;
}

/* First unused slot of the handle table, NULL when full. */
MFCI mfci_alloc(void) {
    MFCI mfci = NULL;
    Sint32 i;

    for (i = 0; i < MFCI_MAX_OBJ; i++) {
        if (mfci_obj[i].used == 0) {
            mfci = &mfci_obj[i];
            break;
        }
    }
    return mfci;
}

void mfci_free(MFCI mfci) {
    memset(mfci, 0, sizeof(MFCI_OBJ));
}

/* Rewinds the handle and takes the file's size from its name; sector length 0x800. */
void mfci_reset_hn(MFCI mfci) {
    mfci->sctlen = MFCI_DEF_SCTLEN;
    mfci->fsize_byte = mfCiGetFileSize(mfci->fname);
    mfci->fsize_sct = (mfci->fsize_byte + (mfci->sctlen - 1)) / mfci->sctlen;
    mfci->pos_sct = 0;
    mfci->rqsct = 0;
    mfci->numtr = 0;
    mfci->stat = CVE_FS_ST_IDLE;
    mfci->used = 1;
}

/* Opens the memory file fname, whose name says where it is ("%08x.%08x"). */
void *mfCiOpen(const Char8 *fname, void *prm, CVE_FS_OP rw) {
    MFCI mfci;

    if (fname == NULL) {
        mfci_call_errfn(NULL, "E01100301:fname is null.(mfCiOpen)");
        return NULL;
    }
    if (rw != CVE_FS_OP_READ) {
        mfci_call_errfn(NULL, "E01100302:rw is illigal.(mfCiOpen)");
        return NULL;
    }
    mfci = mfci_alloc();
    if (mfci == NULL) {
        mfci_call_errfn(NULL, "E01100303:not enough handle resource.(mfCiOpen)");
        return NULL;
    }
    strcpy(mfci->fname, fname);
    mfci_reset_hn(mfci);
    return mfci;
}

/* Stops and clears the handle. */
void mfCiClose(void *hn) {
    MFCI mfci = hn;

    if (mfci == NULL) {
        return;
    }
    mfCiStopTr(mfci);
    if (mfci->used == 1) {
        mfci->used = 0;
        mfci_free(mfci);
    }
}

/* Seeks in sectors, clamped to 0..size. */
Sint32 mfCiSeek(void *hn, Sint32 nsct, CVE_FS_SK mode) {
    MFCI mfci = hn;

    if (mfci == NULL) {
        mfci_call_errfn(NULL, "E01100305:handl is null.");
        return 0;
    }
    mfCrsLock();
    if (mode == CVE_FS_SK_SET) {
        mfci->pos_sct = nsct;
    } else if (mode == CVE_FS_SK_END) {
        mfci->pos_sct = mfci->fsize_sct + nsct;
    } else if (mode == CVE_FS_SK_CUR) {
        mfci->pos_sct += nsct;
    }
    mfci->pos_sct = (mfci->pos_sct < mfci->fsize_sct) ? mfci->pos_sct : mfci->fsize_sct;
    mfci->pos_sct = (mfci->pos_sct > 0) ? mfci->pos_sct : 0;
    mfCrsUnlock();
    return mfci->pos_sct;
}

/* Current position in sectors. */
Sint32 mfCiTell(void *hn) {
    MFCI mfci = hn;

    if (mfci == NULL) {
        mfci_call_errfn(NULL, "E01100306:handl is null.");
        return 0;
    }
    return mfci->pos_sct;
}

/* Copies nsct sectors from the memory range into buf, zero-filling past its end, and
 * completes at once. Returns the sectors copied.
 */
Sint32 mfCiReqRd(void *hn, Sint32 nsct, void *buf) {
    MFCI mfci = hn;
    Uint32 adr;
    Uint32 size;
    Sint32 cpy;
    Sint32 rem;
    Sint32 rd_ofst;
    Sint32 rd_nbyte;

    if (mfci == NULL) {
        mfci_call_errfn(NULL, "E01100307:handl is null.");
        return 0;
    }
    if (nsct < 0) {
        mfci_call_errfn(mfci, "E01100308:nsct < 0.(mfCiReqRd)");
        return 0;
    }
    if (buf == NULL) {
        mfci_call_errfn(mfci, "E01100309:buf is null.(mfCiReqRd)");
        return 0;
    }
    if (nsct == 0) {
        mfci->stat = CVE_FS_ST_COMPLETE;
        return 0;
    }
    if (mfci->stat == CVE_FS_ST_TRANS) {
        return 0;
    }
    mfCrsLock();
    mfci->numtr = 0;
    rem = mfci->fsize_sct - mfci->pos_sct;
    if (nsct < rem) {
        rem = nsct;
    }
    mfci->rqsct = rem;
    rd_ofst = mfci->pos_sct * mfci->sctlen;
    rd_nbyte = mfci->rqsct * mfci->sctlen;
    if (rd_nbyte == 0) {
        mfci->stat = CVE_FS_ST_COMPLETE;
        mfCrsUnlock();
        return 0;
    }
    mfci->rd_ofst = rd_ofst;
    mfci->rd_nbyte = rd_nbyte;
    mfci->stat = CVE_FS_ST_TRANS;
    adr = mfci_get_adr_size(mfci->fname, &size);
    cpy = mfci->rd_nbyte;
    if (cpy > (Sint32)(size - mfci->rd_ofst)) {
        cpy = size - mfci->rd_ofst;
    }
    mfCrsUnlock();
    memcpy(buf, (void *)(adr + mfci->rd_ofst), mfci->rd_nbyte);
    memset((Uint8 *)buf + cpy, 0, mfci->rd_nbyte - cpy);
    mfCrsLock();
    mfci->numtr = mfci->rqsct * mfci->sctlen;
    mfci->pos_sct += mfci->rqsct;
    mfci->stat = CVE_FS_ST_COMPLETE;
    mfCrsUnlock();
    return mfci->rqsct;
}

/* Marks the handle stopped (memory reads complete synchronously). */
void mfCiStopTr(void *hn) {
    MFCI mfci = hn;

    if (mfci == NULL) {
        mfci_call_errfn(NULL, "E0092912:handl is null.");
        return;
    }
    mfCrsLock();
    mfci->stat = CVE_FS_ST_IDLE;
    mfCrsUnlock();
}

/* The state of the last request. */
CVE_FS_ST mfCiGetStat(void *hn) {
    MFCI mfci = hn;

    if (mfci == NULL) {
        mfci_call_errfn(NULL, "E0092912:handl is null.");
        return CVE_FS_ST_IDLE;
    }
    return (CVE_FS_ST)mfci->stat;
}

/* Sector length in bytes (0x800 by default). */
Sint32 mfCiGetSctLen(void *hn) {
    MFCI mfci = hn;

    if (mfci == NULL) {
        mfci_call_errfn(NULL, "E0040301:handl is null.");
        return 0;
    }
    return mfci->sctlen;
}

/* Changes the sector length and rescales the file size, position and transfer count. */
void mfCiSetSctLen(void *hn, Sint32 sctlen) {
    MFCI mfci = hn;
    Sint32 posbyte;

    if (mfci == NULL) {
        mfci_call_errfn(NULL, "E0040302:handl is null.");
        return;
    }
    posbyte = mfci->pos_sct * mfci->sctlen;
    mfci->sctlen = sctlen;
    mfci->fsize_sct = (mfci->fsize_byte + (mfci->sctlen - 1)) / mfci->sctlen;
    mfci->pos_sct = posbyte / mfci->sctlen;
    mfci->numtr = mfci->rqsct * sctlen;
}

/* Bytes transferred by the last read request. */
Sint32 mfCiGetNumTr(void *hn) {
    MFCI mfci = hn;

    if (mfci == NULL) {
        mfci_call_errfn(NULL, "E0092912:handl is null.");
        return 0;
    }
    return mfci->numtr;
}

/* Opens a file by its number instead of its name (0x152F28 in the PS2 release). It never uses the
 * number, and the handle gets its size from the name that an earlier user left in the slot. */
MFCI mfCiOpenEntry(Sint32 entry, void *prm, CVE_FS_OP rw) {
    MFCI mfci;

    if (entry <= 0) {
        mfci_call_errfn(NULL, "E1041001:invalid entry number.(mfCiOpenEntry)");
        return NULL;
    }
    if (rw != CVE_FS_OP_READ) {
        mfci_call_errfn(NULL, "E1041002:rw is illigal.(mfCiOpenEntry)");
        return NULL;
    }
    mfci = mfci_alloc();
    if (mfci == NULL) {
        mfci_call_errfn(NULL, "E1041002:not enough handle resource.(mfCiOpenEntry)");
        return NULL;
    }
    mfci_reset_hn(mfci);
    return mfci;
}

/* The device's option function: 201 returns the handle's transfer count, 203 and 205 the size of a
 * named memory file, the other function ids 0. hn is a handle or a file name depending on fnid; a
 * and b are unused. */
Sint32 mfCiOptFn1(void *hn, Sint32 fnid, Sint32 a, Sint32 b) {
    const Char8 *fname = hn;
    Sint32 ret = 0;

    if (hn == NULL) {
        return 0;
    }
    switch (fnid) {
    case 200:
        ret = 0;
        break;
    case 201:
        ret = mfCiGetNumTr(hn);
        break;
    case 202:
        ret = 0;
        break;
    case 203:
        ret = mfCiGetFileSize(fname);
        break;
    case 204:
        ret = 0;
        break;
    case 205:
        ret = mfCiGetFileSize(fname);
        break;
    case 299:
        ret = 0;
        break;
    }
    return ret;
}
