#ifndef GAME_FN_803424B0_H
#define GAME_FN_803424B0_H

#include <dolphin/types.h>
#include "Game/AdvRealStaffRoll.h"
#include "rw/rwcore.h"
#include "layout_check.h"

/* The bitmap font of the staff roll (placeholder name; member names inferred). It draws text with
 * the "font" texture of a texture dictionary and the glyph rectangles of StafRoll.srd, one
 * textured quad per character. */
class UnkStaffRollFont_80342E00 {
  public:
    /* Takes the scale, the spacing and the glyphs from roll's data (roll->data must be loaded). */
    UnkStaffRollFont_80342E00(const UnkStaffRollState_80342244 *roll, RwTexDictionary *dict);
    ~UnkStaffRollFont_80342E00();

    /* Sets the origin that line positions are relative to. */
    void fn_80342DB8(int x, int y);
    /* Sets the colour of the four vertices of the quad. */
    void fn_80342D7C(const RwRGBA *color);
    /* Looks up the "font" texture (nothing when the dictionary has none), takes the texel scale
     * from its raster and sets the raster as the texture of later primitives. */
    void fn_80342CDC();
    /* Draws a line: the SEGA logo for kind 2, else its text. */
    void fn_80342B94(const UnkStaffRollLine_80341CD4 *line);
    /* Draws the character c at (*x, y) and advances *x by the glyph's scaled width; characters
     * outside the glyph table draw nothing. */
    void fn_80342960(int *x, int y, u8 c);
    /* Draws the SEGA logo with its top left corner at (x, y). text (the line's text) is not
     * used. */
    void fn_80342794(int x, int y, const char *text);
    /* Applies the escape sequence after a '%' (text points at its letter) and returns the first
     * character after it. */
    char *fn_803424B0(char *text);
    /* Reads a hex digit pair of a colour escape (name inferred). */
    int ReadHexPair(char *text);

    /* 0x00 */ float m_baseScale;
    /* 0x04 */ float m_scale;
    /* 0x08 */ s32 m_spacing;
    /* 0x0C */ const UnkStaffRollGlyph_80341CD4 *m_glyphs;
    /* 0x10 */ u32 m_glyphCount;
    /* 0x14 */ RwTexDictionary *m_dict;
    /* 0x18 */ float m_texelU;
    /* 0x1C */ float m_texelV;
    /* 0x20 */ RwIm2DVertex m_vertices[4]; /* the quad, as a triangle strip */
    /* 0x80 */ s32 m_x;
    /* 0x84 */ s32 m_y;
};
CHECK_SIZEOF(UnkStaffRollFont_80342E00, 0x88);

#endif
