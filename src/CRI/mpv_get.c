/* CRI MPV (mpv_get.c): returns values of the stream and the current picture: the attributes, the
 * bit rate, the size and the delay of the VBV buffer and the link flags of the GOP. */
#include <stddef.h>

#include "CRI/mpv.h"

/* Copy of the picture attributes of the last decoded headers (size, rate, temporal reference, type,
 * GOP timecode, header counts). */
Sint32 MPV_GetPicAtr(MPV hn, MPV_PICATR *picatr) {
    MPV_OBJ *mpv = hn;

    if (MPVLIB_CheckHn(mpv) != 0) {
        return MPVERR_SetCode(NULL, 0xFF03020C);
    }
    *picatr = mpv->picatr;
    return 0;
}

/* bit_rate of the sequence header (400 bit/s units). */
Sint32 MPV_GetBitRate(MPV hn, Sint32 *bitrate) {
    MPV_OBJ *mpv = hn;

    if (MPVLIB_CheckHn(mpv) != 0) {
        return MPVERR_SetCode(NULL, 0xFF03020D);
    }
    *bitrate = mpv->bitrate;
    return 0;
}

/* vbv_buffer_size in bytes (<< 11), vbv_delay, and the delay in bytes (delay * bitrate / 1800; -1
 * for variable bit rate 0x3FFFF). */
Sint32 MPV_GetVbvBufSiz(MPV hn, Sint32 *bufsiz, Sint32 *delay, Sint32 *delay_byte) {
    MPV_OBJ *mpv = hn;

    if (MPVLIB_CheckHn(mpv) != 0) {
        return MPVERR_SetCode(NULL, 0xFF03020F);
    }
    *bufsiz = mpv->vbv_size << 11;
    *delay = mpv->vbv_delay;
    if (mpv->bitrate == 0x3FFFF) {
        *delay_byte = -1;
    } else {
        *delay_byte = (mpv->vbv_delay * mpv->bitrate) / 1800;
    }
    return 0;
}

/* closed_gop and broken_link of the last GOP header. */
Sint32 MPV_GetLinkFlg(MPV hn, Sint32 *flg1, Sint32 *flg2) {
    MPV_OBJ *mpv = hn;

    if (MPVLIB_CheckHn(mpv) != 0) {
        return MPVERR_SetCode(NULL, 0xFF03020E);
    }
    *flg1 = mpv->linkflg1;
    *flg2 = mpv->linkflg2;
    return 0;
}
