#ifndef CRI_SUD_H
#define CRI_SUD_H

/* CRI SUD (sud_lib.c): the record "<SUDPS_>" that the encoder writes into the user data of each
 * picture. */

#include "CRI/cri_xpt.h"

#ifdef __cplusplus
extern "C" {
#endif

void SUD_Init(void);
void SUD_Finish(void);
Bool SUD_AnalyTypeDivField(Uint8 *dat, Sint32 size);
Bool SUD_AnalyTypeCcs(Uint8 *dat, Sint32 size);
void SUD_SearchSudDat(Uint8 *dat, Sint32 size, void **sud, Sint32 *sudsize);
Sint32 SUD_GetSudDatSize(void *sud);

#ifdef __cplusplus
}
#endif

#endif
