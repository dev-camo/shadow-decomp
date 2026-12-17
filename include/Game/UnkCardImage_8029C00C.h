#ifndef GAME_UNKCARDIMAGE_8029C00C_H
#define GAME_UNKCARDIMAGE_8029C00C_H

#include "layout_check.h"
#include <dolphin/types.h>

/* The header, banner and icon block at the start of a memory-card file (placeholder name after
 * its constructor at USA (GUPE8P) 0x8029C00C; no virtual functions, so no RTTI name). Its file
 * has no source yet; only what TMemoryCardCtrl calls is declared, and the descriptions come from
 * the bodies. */
class UnkCardImage_8029C00C {
  public:
    /* Allocates the 0x30-byte object and constructs it from the banner and icon texture data and
     * palettes, the icon count, two further words and the 32-character title and comment, or
     * returns null when the allocation fails (parameter meanings inferred from the constructor's
     * size computation). */
    static UnkCardImage_8029C00C *fn_8029C16C(void *banner, void *bannerPalette, void *icons,
                                              void *iconPalette, int iconCount, int arg5, int arg6,
                                              const char *title, const char *comment);
    /* Frees the 0x40-byte title and comment block. */
    ~UnkCardImage_8029C00C();

    /* Writes the block to buffer and returns its size. */
    u32 fn_8029BE98(void *buffer);
    /* Returns the size of the block. */
    u32 fn_8029BFB0();

    /* 0x00 */ u8 field_0x0[0x30];
};
CHECK_SIZEOF(UnkCardImage_8029C00C, 0x30);

#endif
