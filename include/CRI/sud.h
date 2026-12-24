#ifndef CRI_SUD_H
#define CRI_SUD_H

/* CRI SUD (sud_lib.c): the record "<SUDPS_>" that the encoder writes into the user data of each
 * picture. */

#include "CRI/cri_xpt.h"

#ifdef __cplusplus
extern "C" {
#endif

Sint32 SUD_GetSudDatSize(void *sud);
void SUD_SearchSudDat(Uint8 *dat, Sint32 size, void **sud, Sint32 *sudsize);
Bool SUD_AnalyTypeCcs(Uint8 *dat, Sint32 size);
Bool SUD_AnalyTypeDivField(Uint8 *dat, Sint32 size);
void SUD_Finish(void);
void SUD_Init(void);

#ifdef __cplusplus
}
#endif

#endif
