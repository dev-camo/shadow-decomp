/* CRI MPV (mpv_frm.c): decodes a picture from a joint into the buffers of an MPV_FRM, or skips to
 * the next picture, GOP, sequence header or end code. Meanwhile the quantisation registers have the
 * values that the paired-single code needs. */
#include <stddef.h>

#include "CRI/dct.h"
#include "CRI/mpv.h"
#include "CRI/sj.h"
#include "CRI/uty.h"

/* Nothing to initialise. */
void MPVFRM_Init(void) {}

/* Decodes the picture at the front of sj into frm's buffers: saves and sets the GQRs, initialises
 * the output reference planes and the motion compensation block tables, runs the picture header
 * and slice decoder, then returns the picture attributes and the picture counts of the call in
 * *frm.
 * MPEG-2 streams go to the M2V decoder, which this library does not contain. (sic) In that case the
 * GQRs are not restored. */
Sint32 MPV_DecodeFrmSj(MPV hn, SJ sj, MPV_FRM *frm) {
    MPV_OBJ *mpv = hn;
    UTY_GQR gqr;
    Sint32 errcnt;
    Sint32 rcvcnt;
    Sint32 ret;

    if (MPVLIB_CheckHn(mpv) != 0) {
        return MPVERR_SetCode(NULL, 0xFF030209);
    }
    UTY_PushGqr(&gqr);
    MPVUMC_SetGqr();
    DCT_FsriSetGqr();
    if (mpv->m2v_mode == 2) {
        return MPVM2V_DecodeFrm(mpv, sj, frm);
    }
    errcnt = mpv->errinf.errcnt;
    rcvcnt = mpv->errinf.rcvcnt;
    mpv->frm = *frm;
    MPVUMC_InitOutRfb(mpv);
    MPVCMC_InitMcOiRt(mpv);
    MPVCMC_SetCcnt(mpv);
    MPVCDEC_InitFrm(mpv);
    ret = MPVHDEC_DecPicture(mpv, sj);
    MPVUMC_EndOfFrame(mpv);
    *frm->picatr = mpv->picatr;
    frm->errcnt = mpv->errinf.errcnt - errcnt;
    frm->rcvcnt = mpv->errinf.rcvcnt - rcvcnt;
    UTY_PopGqr(&gqr);
    return ret;
}

/* Advances the stream joint past the current picture: consumes start codes until one of the
 * MPV_DLM_PIC_BOUND classes is reached. Error 0xFF030305 if the data ends first.
 */
Sint32 MPV_SkipFrmSj(MPV hn, SJ sj) {
    MPV_OBJ *mpv = hn;
    Sint32 code;
    Sint32 delim;

    if (MPVLIB_CheckHn(mpv) != 0) {
        return MPVERR_SetCode(NULL, 0xFF03020A);
    }
    code = 0xFF030305;
    for (;;) {
        delim = MPV_GoNextDelimSj(sj);
        if (delim == 0) {
            break;
        }
        if (delim & MPV_DLM_PIC_BOUND) {
            code = 0;
            break;
        }
        if (MPV_MoveChunk(sj, SJ_LIN_DATA, 4) != 4) {
            break;
        }
    }
    return MPVERR_SetCode(mpv, code);
}
