/* CRI Sofdec MW player (mwsfx_ARGB8888PLN.c): converts a frame to ARGB8888. */
#include "CRI/cft.h"
#include "CRI/mwsfd.h"

/* Converts the frame into ARGB8888 pixels at out, 4 bytes a pixel. */
void mwPlyFxCnvFrmARGB8888(MWPLY mwply, MwsfdFrmObj *frm, Uint8 *out) {
    MWPLY_OBJ *obj = mwply;
    SFX_OBJ *sfx = obj->sfx;

    SFX_SetBytePerPixelOutBuf(sfx, 4);
    SFX_SetCopyAlphaCbFunc(sfx, CFT_Ycc420plnToA256V);
    SFX_SetMakeLumiTableCbFunc(sfx, CFT_MakeArgb8888AlpLumiTbl);
    SFX_SetMakeAlp3TableCbFunc(sfx, CFT_MakeArgb8888Alp3211Tbl);
    SFX_SetMakeAlp3110TableCbFunc(sfx, CFT_MakeArgb8888Alp3110Tbl);
    SFX_SetMakeColAdjTableCbFunc(sfx, CFT_MakeArgb8888ColAdjTbl);
    MWSFSFX_CnvFrmByCbFunc(mwply, frm, out, CFT_Ycc420plnToArgb8888);
}
