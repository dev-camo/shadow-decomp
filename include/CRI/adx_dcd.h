#ifndef CRI_ADX_DCD_H
#define CRI_ADX_DCD_H

/* The header of ADX data (adx_dcd.c) and the decoders for its blocks (adx_dcd3.c, adx_dcd5.c) */
#include "CRI/cri_xpt.h"

/* The first two bytes of a header, those of the block behind the sound, and the records of the
 * header */
#define ADX_HDR 0x8000
#define ADX_FOOTER 0x8001
#define ADX_AINF 0x41494E46 /* "AINF" */
#define ADX_CINF 0x43494E46 /* "CINF" */

#ifdef __cplusplus
extern "C" {
#endif

/* adx_dcd.c: prediction coefficients for an encoder cut-off frequency */
void ADX_GetCoefficient(Sint32 cof, Sint32 sfreq, Sint16 *k0, Sint16 *k1);

/* adx_dcd.c: ADX header fields */
Sint32 ADX_CalcHdrInfoLen(Sint32 loop, Sint32 infolen, Sint32 ofst, Sint32 align);
Sint32 ADX_DecodeFooter(Sint8 *ibuf, Sint32 ibuflen, Sint16 *dlen);
Sint32 ADX_ScanInfoCode(Sint8 *ibuf, Sint32 ibuflen, Sint16 *dlen);
Sint32 ADX_DecodeInfoAinf(Sint8 *ibuf, Sint32 ibuflen, Sint32 *ainf_len, void *ainf,
                          Sint16 *def_outvol, Sint16 *def_pan);
Sint32 ADX_DecodeInfoExLoop(Sint8 *ibuf, Sint32 ibuflen, Sint32 *lp_ins_nsmpl, Sint16 *nloop,
                            Sint16 *lp_type, Sint32 *lp_spos, Sint32 *lp_sofst, Sint32 *lp_epos,
                            Sint32 *lp_eofst);
Sint32 ADX_DecodeInfoExIdly(Sint8 *ibuf, Sint32 ibuflen, Sint16 *idly, Sint16 *idly2);
Sint32 ADX_DecodeInfoExVer(Sint8 *ibuf, Sint32 ibuflen, Uint8 *ver, Uint8 *rev);
Sint32 ADX_DecodeInfoExADPCM2(Sint8 *ibuf, Sint32 ibuflen, Sint16 *cof);
Sint32 ADX_DecodeInfo(Sint8 *ibuf, Sint32 ibuflen, Sint16 *dlen, Sint8 *code, Sint8 *bps,
                      Sint8 *blksize, Sint8 *nch, Sint32 *sfreq, Sint32 *total_nsmpl,
                      Sint32 *nsmpl_blk);

/* adx_dcd5.c: decode nblk blocks; key is the running scale key */
Sint32 ADX_DecodeMono4(Sint8 *ibuf, Sint32 nblk, Sint16 *obuf, Sint16 *dly, Sint16 k0, Sint16 k1,
                       Sint16 *key, Sint16 km, Sint16 ka);
Sint32 ADX_DecodeSte4(Sint8 *ibuf, Sint32 nblk, Sint16 *obuf_l, Sint16 *dly_l, Sint16 *obuf_r,
                      Sint16 *dly_r, Sint16 k0, Sint16 k1, Sint16 *key, Sint16 km, Sint16 ka);
Sint32 ADX_DecodeSte4AsSte(Sint8 *ibuf, Sint32 nblk, Sint16 *obuf_l, Sint16 *dly_l, Sint16 *obuf_r,
                           Sint16 *dly_r, Sint16 k0, Sint16 k1, Sint16 *key, Sint16 km, Sint16 ka);
Sint32 ADX_DecodeSte4AsMono(Sint8 *ibuf, Sint32 nblk, Sint16 *obuf_l, Sint16 *dly_l, Sint16 *obuf_r,
                            Sint16 *dly_r, Sint16 k0, Sint16 k1, Sint16 *key, Sint16 km, Sint16 ka);

/* adx_dcd3.c */
extern Sint32 adx_decode_output_mono_flag;
void ADX_SetDecodeSteAsMonoSw(Sint32 flag);

#ifdef __cplusplus
}
#endif

#endif
