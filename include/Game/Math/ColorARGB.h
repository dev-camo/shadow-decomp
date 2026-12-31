#ifndef GAME_MATH_COLORARGB_H
#define GAME_MATH_COLORARGB_H

#include <dolphin/types.h>
#include "layout_check.h"

/* A colour of four bytes. The names of the class, its members and its function are inferred:
 * Test::EffBelt reads the first byte as alpha and passes the other three to RwIm3DVertexSetRGBA as
 * red, green and blue. */
struct ColorARGB {
    ColorARGB() {}
    ColorARGB(u8 alpha_, u8 red_, u8 green_, u8 blue_);
    /* An opaque colour. */
    ColorARGB(u8 red_, u8 green_, u8 blue_);

    /* Subtracts each byte of amount from the same byte of the colour and stops at 0. It is a
     * member: the North American Xbox release (0x3108D0) has the colour in ecx. */
    void Subtract(const ColorARGB &amount);

    /* 0x0 */ u8 alpha;
    /* 0x1 */ u8 red;
    /* 0x2 */ u8 green;
    /* 0x3 */ u8 blue;
};
CHECK_SIZEOF(ColorARGB, 0x4);

/* Ten opaque colours (names inferred from their values). The game uses four of them: black, green,
 * magenta and red. */
extern const ColorARGB g_colorBlack;
extern const ColorARGB g_colorBlue;
extern const ColorARGB g_colorCyan;
extern const ColorARGB g_colorGray;
extern const ColorARGB g_colorGreen;
extern const ColorARGB g_colorLightGray;
extern const ColorARGB g_colorMagenta;
extern const ColorARGB g_colorRed;
extern const ColorARGB g_colorWhite;
extern const ColorARGB g_colorYellow;

#endif
