#ifndef GAME_UNKCARDIMAGE_8029C00C_H
#define GAME_UNKCARDIMAGE_8029C00C_H

#include "layout_check.h"
#include <dolphin/types.h>

/* The comment, banner and icon block at the start of a memory-card file (placeholder name after
 * its constructor at USA (GUPE8P) 0x8029C00C; no virtual functions, so no RTTI name). The block
 * holds the title and the comment in 32-byte fields (strncpy leaves a 32-character text without a
 * terminator), then the banner (a C8 texture and its palette, or an RGB5A3 texture), then the
 * icons (C8 textures and one palette, or RGB5A3 textures). */
class UnkCardImage_8029C00C {
  public:
    /* Allocates the object and constructs it, or returns null when the allocation fails. */
    static UnkCardImage_8029C00C *fn_8029C16C(void *banner, void *bannerPalette, void *icons,
                                              void *iconPalette, int iconCount, int iconAnim,
                                              int iconSpeed, const char *title,
                                              const char *comment);
    /* A null banner means none; a null palette means an RGB5A3 texture. Without icons the block
     * gets one generated icon. iconAnim 1 bounces the animation; iconSpeed 0, 1 and other values
     * select the fast, middle and slow speeds. */
    UnkCardImage_8029C00C(void *banner, void *bannerPalette, void *icons, void *iconPalette,
                          int iconCount, int iconAnim, int iconSpeed, const char *title,
                          const char *comment);
    /* Frees the title and comment block. */
    ~UnkCardImage_8029C00C();

    /* Writes the block to buffer and returns its size. */
    u32 fn_8029BE98(void *buffer);
    /* Returns the size of the block. */
    u32 fn_8029BFB0();
    /* Return the CARDStat animation, icon speed, icon format and banner format values. */
    int fn_8029BE10();
    int fn_8029BE2C();
    int fn_8029BE5C();
    int fn_8029BE70();

    /* 0x00 */ u32 field_0x0;
    /* The title and the comment, 32 characters each. */
    /* 0x04 */ char *field_0x4;
    /* 0x08 */ void *field_0x8;
    /* 0x0C */ void *field_0xC;
    /* 0x10 */ void *field_0x10;
    /* 0x14 */ void *field_0x14;
    /* The offsets of the comment, the banner and the icons in the block. */
    /* 0x18 */ u32 field_0x18;
    /* 0x1C */ u32 field_0x1C;
    /* 0x20 */ u32 field_0x20;
    /* 0x24 */ int field_0x24;
    /* 0x28 */ int field_0x28;
    /* 0x2C */ int field_0x2C;
};
CHECK_SIZEOF(UnkCardImage_8029C00C, 0x30);

#endif
