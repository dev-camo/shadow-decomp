#ifndef GAME_ADVERTISE_STAFFROLLFONT_H
#define GAME_ADVERTISE_STAFFROLLFONT_H

#include <dolphin/types.h>
#include "Game/Advertise/AdvRealStaffRoll.h"
#include "rw/rwcore.h"
#include "layout_check.h"

namespace AdvReal {
namespace StaffRoll {

/* The bitmap font of the staff roll (class, file and member names inferred). It draws text with
 * the "font" texture of a texture dictionary and the glyph rectangles of StafRoll.srd, one
 * textured quad per character. */
class StaffRollFont {
  public:
    /* Takes the scale, the spacing and the glyphs from roll's data (roll->data must be loaded). */
    StaffRollFont(const StaffRollState *roll, RwTexDictionary *dict);
    ~StaffRollFont();

    /* Sets the origin that line positions are relative to. */
    void SetOrigin(int x, int y);
    /* Sets the colour of the four vertices of the quad. */
    void SetColor(const RwRGBA *color);
    /* Looks up the "font" texture (nothing when the dictionary has none), takes the texel scale
     * from its raster and sets the raster as the texture of later primitives. */
    void BindFontTexture();
    /* Draws a line: the SEGA logo for KIND_SEGA_LOGO, else its text. */
    void DrawLine(const StaffRollLine *line);
    /* Draws the character c at (*x, y) and advances *x by the glyph's scaled width; characters
     * outside the glyph table draw nothing. Takes plain char (unsigned on GameCube; loaded with lb
     * in DrawLine at PS2 release (SLUS-21261) 0x64E0D4). */
    void DrawChar(int *x, int y, char c);
    /* Draws the SEGA logo with its top left corner at (x, y). text (the line's text) is not
     * used. */
    void DrawSegaLogo(int x, int y, const char *text);
    /* Applies the control character after a '%' (text points at its letter) and returns the first
     * character after it. The word is the game's: the North American Xbox release reports an
     * unknown letter as an "undefined control character" (0x29D735). */
    char *ApplyControlCharacter(char *text);
    /* Reads the two hex digits of a colour's red, green or blue (name inferred). */
    int ReadHexPair(char *text);

    /* 0x00 */ float m_baseScale;
    /* 0x04 */ float m_scale;
    /* 0x08 */ s32 m_spacing;
    /* 0x0C */ const StaffRollGlyph *m_glyphs;
    /* 0x10 */ u32 m_glyphCount;
    /* 0x14 */ RwTexDictionary *m_dict;
    /* 0x18 */ float m_texelU;
    /* 0x1C */ float m_texelV;
    /* 0x20 */ RwIm2DVertex m_vertices[4]; /* the quad, as a triangle strip */
    /* 0x80 */ s32 m_x;
    /* 0x84 */ s32 m_y;
};
CHECK_SIZEOF(StaffRollFont, 0x88);

} // namespace StaffRoll
} // namespace AdvReal

#endif
