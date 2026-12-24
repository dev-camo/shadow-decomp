#ifndef CRI_SJ_H
#define CRI_SJ_H

/* CRI SJ, the stream joints (sj_*.c), through which all parts of the library pass their data on. A
 * handle points to a record whose first word is the table of its functions. */
#include "CRI/cri_xpt.h"
#include "layout_check.h"

typedef struct SJ_OBJ *SJ;

typedef struct {
    Sint8 *data; /* 0x00 */
    Sint32 len;  /* 0x04 */
} SJCK;
CHECK_SIZEOF(SJCK, 0x8);

typedef struct _UUID {
    Uint32 Data1;   /* 0x00 */
    Uint16 Data2;   /* 0x04 */
    Uint16 Data3;   /* 0x06 */
    Uint8 Data4[8]; /* 0x08 */
} UUID;
CHECK_SIZEOF(UUID, 0x10);

/* the two sides of a joint: space to write to and data to read */
#define SJ_LIN_FREE 0
#define SJ_LIN_DATA 1

/* SJ_GetChunk: all that is there */
#define SJCK_LEN_MAX 0x7FFFFFFF

/* error code of the error callback: a wrong argument */
#define SJ_ERR_PRM (-3)

typedef struct {
    void *QueryInterface;                                                          /* 0x00 */
    void *AddRef;                                                                  /* 0x04 */
    void *Release;                                                                 /* 0x08 */
    void (*Destroy)(SJ sj);                                                        /* 0x0C */
    const UUID *(*GetUuid)(SJ sj);                                                 /* 0x10 */
    void (*Reset)(SJ sj);                                                          /* 0x14 */
    void (*GetChunk)(SJ sj, Sint32 id, Sint32 nbyte, SJCK *ck);                    /* 0x18 */
    void (*UngetChunk)(SJ sj, Sint32 id, SJCK *ck);                                /* 0x1C */
    void (*PutChunk)(SJ sj, Sint32 id, SJCK *ck);                                  /* 0x20 */
    Sint32 (*GetNumData)(SJ sj, Sint32 id);                                        /* 0x24 */
    Sint32 (*IsGetChunk)(SJ sj, Sint32 id, Sint32 nbyte, Sint32 *rbyte);           /* 0x28 */
    void (*EntryErrFunc)(SJ sj, void (*func)(void *obj, Sint32 ecode), void *obj); /* 0x2C */
} SJ_IF;
CHECK_SIZEOF(SJ_IF, 0x30);

struct SJ_OBJ {
    SJ_IF *vtbl; /* 0x00 */
};
CHECK_SIZEOF(struct SJ_OBJ, 0x4);

#define SJ_Destroy(sj) (*(sj)->vtbl->Destroy)(sj)
#define SJ_Reset(sj) (*(sj)->vtbl->Reset)(sj)
#define SJ_GetChunk(sj, id, nbyte, ck) (*(sj)->vtbl->GetChunk)((sj), (id), (nbyte), (ck))
#define SJ_PutChunk(sj, id, ck) (*(sj)->vtbl->PutChunk)((sj), (id), (ck))
#define SJ_UngetChunk(sj, id, ck) (*(sj)->vtbl->UngetChunk)((sj), (id), (ck))
#define SJ_GetNumData(sj, id) (*(sj)->vtbl->GetNumData)((sj), (id))
#define SJ_GetUuid(sj) (*(sj)->vtbl->GetUuid)(sj)

#ifdef __cplusplus
extern "C" {
#endif

/* sj_utl.c */
void SJ_SplitChunk(SJCK *ck, Sint32 nbyte, SJCK *ck1, SJCK *ck2);
void SJ_GetTagContent(Sint8 *tag, SJCK *cko);
Sint8 *SJ_SearchTag(SJCK *cki, const Char8 *kw, const Char8 *endkw, SJCK *cko);

/* sj_crs.c */
void SJCRS_Lock(void);
void SJCRS_Unlock(void);
void SJCRS_Init(void);
void SJCRS_Finish(void);

/* sj_mem.c */
SJ SJMEM_Create(Sint8 *data, Sint32 dtsize);
void *SJMEM_GetBufPtr(SJ sj);
Sint32 SJMEM_GetBufSize(SJ sj);
void SJMEM_Error(void *obj, Sint32 ecode);
void SJMEM_Init(void);
void SJMEM_Finish(void);

/* sj_rbf.c */
SJ SJRBF_Create(Sint8 *buf, Sint32 bsize, Sint32 xsize);
Sint32 SJRBF_GetFlowCnt(SJ sj, Sint32 id, Sint32 dir);
Sint32 SJRBF_GetXtrSize(SJ sj);
void SJRBF_SetFlowCnt(SJ sj, Sint32 id, Sint32 dir, Sint32 nbyte);
Sint32 SJRBF_GetBufSize(SJ sj);
void *SJRBF_GetBufPtr(SJ sj);
void SJRBF_Error(void *obj, Sint32 ecode);
void SJRBF_Init(void);
void SJRBF_Finish(void);

/* sj_err.c */
void SJERR_CallErr(Char8 *msg);

/* sj_uni.c */
void SJUNI_Init(void);
void SJUNI_Finish(void);

#ifdef __cplusplus
}
#endif

#endif
