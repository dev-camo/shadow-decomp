/* The comment, banner and icon block of a memory-card file. The access object's step function at
 * USA (GUPE8P) 0x8029A5C0 calls the four small functions 0x8029BE10-0x8029BE98 (at 0x8029A61C,
 * 0x8029A640, 0x8029A658 and 0x8029A6C0), which the compiler would expand if they were in the same
 * file. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/UnkCardImage_8029C00C.h"
#include <cstring>
#include <dolphin/card.h>

UnkCardImage_8029C00C *UnkCardImage_8029C00C::fn_8029C16C(void *banner, void *bannerPalette,
                                                          void *icons, void *iconPalette,
                                                          int iconCount, int iconAnim,
                                                          int iconSpeed, const char *title,
                                                          const char *comment) {
    return new UnkCardImage_8029C00C(banner, bannerPalette, icons, iconPalette, iconCount, iconAnim,
                                     iconSpeed, title, comment);
}

UnkCardImage_8029C00C::UnkCardImage_8029C00C(void *banner, void *bannerPalette, void *icons,
                                             void *iconPalette, int iconCount, int iconAnim,
                                             int iconSpeed, const char *title,
                                             const char *comment) {
    char *text;

    field_0x8 = banner;
    field_0xC = bannerPalette;
    field_0x10 = icons;
    field_0x14 = iconPalette;
    field_0x24 = iconCount;
    field_0x28 = iconAnim;
    field_0x2C = iconSpeed;
    field_0x4 = new char[64];
    memset(field_0x4, 0, 64);
    text = field_0x4;
    strncpy(text, title, 32);
    strncpy(text + 32, comment, 32);
    field_0x18 = 0;
    field_0x0 = 64;
    field_0x1C = field_0x0;
    if (field_0x8 != NULL) {
        if (field_0xC == NULL) {
            field_0x0 += 0x1800;
        } else {
            field_0x0 += 0xC00 + 0x200;
        }
    }
    field_0x20 = field_0x0;
    if (field_0x24 <= 0 || field_0x10 == NULL) {
        field_0x24 = 1;
        field_0x10 = NULL;
        field_0x14 = NULL;
    }
    if (field_0x24 > 8) {
        field_0x24 = 8;
    }
    if (field_0x14 == NULL) {
        field_0x0 += field_0x24 * 0x800;
    } else {
        //! @bug The C8 icon size uses the iconCount argument, not the clamped count.
        field_0x0 += iconCount * 0x400 + 0x200;
    }
}

UnkCardImage_8029C00C::~UnkCardImage_8029C00C() {
    if (field_0x4 != NULL) {
        delete[] field_0x4;
    }
}

u32 UnkCardImage_8029C00C::fn_8029BFB0() {
    return field_0x0;
}

u32 UnkCardImage_8029C00C::fn_8029BE98(void *buffer) {
    u8 *dst = (u8 *)buffer;

    memcpy(dst, field_0x4, 64);
    dst += 64;
    if (field_0x8 != NULL) {
        if (field_0xC == NULL) {
            memcpy(dst, field_0x8, 0x1800);
            dst += 0x1800;
        } else {
            memcpy(dst, field_0x8, 0xC00);
            memcpy(dst + 0xC00, field_0xC, 0x200);
            dst += 0xC00 + 0x200;
        }
    }
    if (field_0x10 == NULL) {
        /* One 32x32 RGB5A3 icon of descending colour values. */
        u16 *pixel = (u16 *)dst;
        u16 color = 0xFFFF;
        int y;
        int x;

        for (y = 0; y < 32; y++) {
            for (x = 0; x < 32; x++) {
                *pixel++ = color--;
            }
        }
    } else if (field_0x14 == NULL) {
        memcpy(dst, field_0x10, field_0x24 * 0x800);
    } else {
        memcpy(dst, field_0x10, field_0x24 * 0x400);
        //! @bug The palette is copied to dst + 1, over the icon data, instead of after it.
        memcpy(dst + 1, field_0x14, field_0x24 * 0x200);
    }
    return field_0x0;
}

int UnkCardImage_8029C00C::fn_8029BE70() {
    if (field_0x8 == NULL) {
        return CARD_STAT_BANNER_NONE;
    }
    return field_0xC == NULL ? CARD_STAT_BANNER_RGB5A3 : CARD_STAT_BANNER_C8;
}

int UnkCardImage_8029C00C::fn_8029BE5C() {
    return field_0x14 == NULL ? CARD_STAT_ICON_RGB5A3 : CARD_STAT_ICON_C8;
}

int UnkCardImage_8029C00C::fn_8029BE2C() {
    switch (field_0x2C) {
    default:
        return CARD_STAT_SPEED_SLOW;
    case 1:
        return CARD_STAT_SPEED_MIDDLE;
    case 0:
        return CARD_STAT_SPEED_FAST;
    }
}

int UnkCardImage_8029C00C::fn_8029BE10() {
    switch (field_0x28) {
    default:
        return CARD_STAT_ANIM_LOOP;
    case 1:
        return CARD_STAT_ANIM_BOUNCE;
    }
}
