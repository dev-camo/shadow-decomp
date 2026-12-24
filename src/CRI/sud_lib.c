/* CRI SUD (sud_lib.c, SUD/GC Ver.0.05): looks for the record "<SUDPS_>" that the encoder writes
 * into the user data of each picture, and checks two of its bytes ('D' at 0x12, 'C' at 0x13). */
#include <string.h>

#include "CRI/sud.h"

/* Length of a "<SUDPS_>" record. */
#define SUD_DAT_SIZE 0x23

const Char8 sud_ver_str[] = "\nCRI SUD/GC Ver.0.05 Build:Feb 28 2005 19:36:35\n";

static const Char8 *sud_dummy;

Sint32 sud_init_cnt;

/* the letters compared at bytes 0x12 and 0x13 (names inferred from the functions using them) */
static const Char8 sud_divfld[] = "D";
static const Char8 sud_ccs[] = "C";

const Char8 *sud_GetVersionStr(void);

/* Module init (once); keeps the version string referenced. */
void SUD_Init(void) {
    if (sud_init_cnt < 1) {
        sud_dummy = sud_GetVersionStr();
        sud_init_cnt++;
    }
}

const Char8 *sud_GetVersionStr(void) {
    return sud_ver_str;
}

/* Releases one SUD_Init. */
void SUD_Finish(void) {
    if (sud_init_cnt > 0) {
        sud_init_cnt--;
    }
}

/* Byte 0x12 of the record is 'D'. */
Bool SUD_AnalyTypeDivField(Uint8 *dat, Sint32 size) {
    if (dat == NULL || size < 0) {
        return FALSE;
    }
    return strncmp((Char8 *)dat + 0x12, sud_divfld, 1) == 0;
}

/* Byte 0x13 of the record is 'C'. */
Bool SUD_AnalyTypeCcs(Uint8 *dat, Sint32 size) {
    if (dat == NULL || size < 0) {
        return FALSE;
    }
    return strncmp((Char8 *)dat + 0x13, sud_ccs, 1) == 0;
}

/* Finds the last "<SUDPS_>" record in the picture user data; *sud points at it and *sudsize is its
 * size, or NULL and 0 when there is none. */
void SUD_SearchSudDat(Uint8 *dat, Sint32 size, void **sud, Sint32 *sudsize) {
    Sint32 i;
    Uint8 *p = dat;

    *sud = NULL;
    *sudsize = 0;
    if (dat == NULL || size <= 0) {
        return;
    }
    for (i = 0; i < size; p++, i++) {
        if (memcmp(p, "<", 1) == 0) {
            if (memcmp(p, "<SUDPS_>", 8) == 0) {
                *sud = p;
                *sudsize = SUD_GetSudDatSize(*sud);
            }
        }
    }
}

Sint32 SUD_GetSudDatSize(void *sud) {
    return (sud == NULL) ? 0 : SUD_DAT_SIZE;
}
