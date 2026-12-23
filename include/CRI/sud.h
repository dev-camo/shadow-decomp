#ifndef CRI_SUD_H
#define CRI_SUD_H

/* CRI SUD: reader for the "<SUDPS_>" record the Sofdec encoder writes into each picture's user data
 * (sud_lib.c). SUD_Finish is named as in the Mortal Kombat: Deception decompilation (see
 * docs/PROVENANCE.md) and in an unstripped PS2 binary of Sonic Heroes.
 */

#include "CRI/cri_xpt.h"

#ifdef __cplusplus
extern "C" {
#endif

void SUD_SearchSudDat(Uint8 *dat, Sint32 size, void **sud, Sint32 *sudsize);
Bool SUD_AnalyTypeCcs(Uint8 *dat, Sint32 size);
Bool SUD_AnalyTypeDivField(Uint8 *dat, Sint32 size);
void SUD_Finish(void);
void SUD_Init(void);

#ifdef __cplusplus
}
#endif

#endif
