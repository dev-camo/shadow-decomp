#ifndef GAME_UNKSCREEN_80272E94_H
#define GAME_UNKSCREEN_80272E94_H

#include "layout_check.h"

/* A rectangle (placeholder name; the original type is unknown). Each record of the table of
 * 0x30-byte records at 0x80584104 in the USA release holds two of them, at 0x8 and 0x18;
 * GiHPGaugeEnemyImpl compares projected screen coordinates with the first, so the records are
 * taken to describe screens (meaning inferred). The member names are inferred from the sums that
 * fn_80063018 and fn_80063008 return. */
struct UnkRect_80272E94 {
    /* 0x0 */ int x;
    /* 0x4 */ int y;
    /* 0x8 */ int width;
    /* 0xC */ int height;
};
CHECK_SIZEOF(UnkRect_80272E94, 0x10);

/* The first word of the table record of the current screen (0x805F0170 in the USA release, a
 * placeholder name): fn_80271D28 stores it together with the screen's index (0x805F0174). It is
 * the entry index that fn_8000F654 projects with. */
extern int lbl_805F0170;

/* The names, the const qualifiers and the parameter types are not known (inferred); the behaviour
 * comes from the bodies. */
extern "C" {
/* Return the addresses of the rectangles 0x8 and 0x18 bytes into the table record of screen. */
UnkRect_80272E94 *fn_80272E94(int screen);
UnkRect_80272E94 *fn_80272E7C(int screen);
/* Return rect's x and its y (0x8000F850 and 0x8000F858 in the USA release). */
int fn_8000F850(const UnkRect_80272E94 *rect);
int fn_8000F858(const UnkRect_80272E94 *rect);
/* Return rect's x plus its width and its y plus its height (0x80063018 and 0x80063008 in the USA
 * release). */
int fn_80063018(const UnkRect_80272E94 *rect);
int fn_80063008(const UnkRect_80272E94 *rect);
}

#endif
