/* CRI Sofdec (sfd_mem.c): the driver for input from memory (SFD_tr_in_mem). The data come through a
 * joint that the user sets (SFD_SetSupplySj), so this driver only declares the buffer ready, and
 * passes the calls for writing by hand on to the ring buffer. */
#include "CRI/sfd.h"

static Sint32 SFMEM_Init(void) {
    return 0;
}

static Sint32 SFMEM_Finish(void) {
    return 0;
}

/* Each pass marks the input buffer as prepared; the caller-supplied stream joint provides the
 * data. */
static Sint32 SFMEM_ExecServer(SFD sfd) {
    SFBUF_SetPrepFlg(sfd, sfd->tr[SFMEM_TR].bufout[0], 1);
    return 0;
}

static Sint32 SFMEM_Create(void) {
    return 0;
}

static Sint32 SFMEM_Destroy(void) {
    return 0;
}

static Sint32 SFMEM_Standby(void) {
    return 0;
}

static Sint32 SFMEM_Start(void) {
    return 0;
}

static Sint32 SFMEM_Stop(void) {
    return 0;
}

static Sint32 SFMEM_Pause(void) {
    return 0;
}

/* Writable region of the input ring (SFBUF_RingGetWrite). */
static Sint32 SFMEM_GetWrite(SFD sfd, SFBUF_RINF *a) {
    return SFBUF_RingGetWrite(sfd, sfd->tr[SFMEM_TR].bufout[0], a);
}

/* Commits `a` bytes written into the input ring (SFBUF_RingAddWrite). */
static Sint32 SFMEM_AddWrite(SFD sfd, Sint32 a, Sint32 b) {
    return SFBUF_RingAddWrite(sfd, sfd->tr[SFMEM_TR].bufout[0], a, b);
}

/* Not an output driver: error 0xFF000501. */
static Sint32 SFMEM_GetRead(SFD sfd) {
    return SFLIB_SetErr(sfd, 0xFF000501);
}

/* Not an output driver: error 0xFF000501. */
static Sint32 SFMEM_AddRead(SFD sfd) {
    return SFLIB_SetErr(sfd, 0xFF000501);
}

/* No seek support (0). */
static Sint32 SFMEM_Seek(void) {
    return 0;
}

const SFD_TR_IF SFD_tr_in_mem = {{
    SFMEM_Init,
    SFMEM_Finish,
    SFMEM_ExecServer,
    SFMEM_Create,
    SFMEM_Destroy,
    SFMEM_Standby,
    SFMEM_Start,
    SFMEM_Stop,
    SFMEM_Pause,
    SFMEM_GetWrite,
    SFMEM_AddWrite,
    SFMEM_GetRead,
    SFMEM_AddRead,
    SFMEM_Seek,
}};
