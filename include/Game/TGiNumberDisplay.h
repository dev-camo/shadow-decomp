#ifndef GAME_TGINUMBERDISPLAY_H
#define GAME_TGINUMBERDISPLAY_H

#include <dolphin/types.h>
#include "rw/rwcore.h"
#include "layout_check.h"

/* TGiNumberDisplay: a 0x4E0-byte object that draws a string of digits with 2D immediate mode
 * quads cut from one texture. The class has no virtual functions and its own file holds no
 * strings; its name comes from the type record of the shared_ptr counted base that the
 * TGiCommandWindow file creates for it, "boost::detail::sp_counted_base_impl<TGiNumberDisplay *,
 * boost::checked_deleter<TGiNumberDisplay>>" (USA (GUPE8P) 0x804EC5D4, reached from the vtable
 * that the counted base's constructor at 0x801FF934 stores). It keeps one four-vertex strip for each of twelve
 * glyphs, which the texture holds in a grid: the digits 0 to 9, then ':' and '/'.
 * folderTargetWindow owns one, and other files use it too (for example the callers at 0x801FE930
 * and 0x803538BC in the USA release). Member names are inferred, and so are the bool return
 * types (the functions return 0 or 1). */
class TGiNumberDisplay {
  public:
    /* One vertex's colour as four words. */
    struct Color {
        /* 0x0 */ int red;
        /* 0x4 */ int green;
        /* 0x8 */ int blue;
        /* 0xC */ int alpha;
    };

    /* The settings that the constructor clears with one 0x50-byte memset (the struct's name and
     * its nesting are inferred from that extent). */
    struct Style {
        /* 0x00 */ float scaleX; /* multiplies m_charWidth */
        /* 0x04 */ float scaleY; /* multiplies m_charHeight */
        /* Set to 1 / RwIm2DGetNearScreenZ(), without a zero check; no function of the class
         * reads it. */
        /* 0x08 */ float field_0x8;
        /* 0x0C */ float spacing; /* added to the scaled width between characters */
        /* The colours of a glyph's vertices: top left, top right, bottom left, bottom right. */
        /* 0x10 */ Color colors[4];
    };

    /* How the object must be used (from what the functions check and what they do not):
     * - The constructor does not set m_texture, m_charWidth or m_charHeight. fn_800BCEA8 sets
     *   m_raster, the only thing fn_800BC7BC tests in the object before it draws, without
     *   setting the character size, and the texture coordinates are still 0. So a draw is
     *   meaningful only after fn_800BCEA8 and then fn_800BCC54 have both returned true.
     * - The texture and its raster are borrowed from the dictionary given to fn_800BCEA8: no
     *   function of the class adds a reference or releases them, and the destructor is empty.
     *   They must stay alive while the object can draw.
     * - fn_800BCC54 divides by textureWidth and textureHeight (as floats) and by columns (as an
     *   integer) without testing them: the caller passes non-zero values. fn_800BCB2C divides 1
     *   by RwIm2DGetNearScreenZ(), which it reads from the render state and does not test
     *   either.
     * - fn_800BC7BC passes text to strlen without a null test, so text is a non-null,
     *   NUL-terminated string. Its characters are digits, ':', '/' and spaces. The glyph index
     *   is only tested for being negative (the mapping and the test are at
     *   0x800BC9C0-0x800BCA08 in the USA release, and the index is used from 0x800BCA0C): ';'
     *   gives 11, the glyph of '/', and every character from '<' (0x3C) to 0xFF gives 12 or
     *   more, which is past the twelve glyphs. A character below '0' other than '/' draws
     *   nothing, as a space does.
     *
     * Clears the raster pointer, the style and the vertices. It does not set m_texture or the
     * character size at 0x4D8 and 0x4DC. */
    TGiNumberDisplay();
    ~TGiNumberDisplay();

    /* Returns false at once for a null dictionary. Otherwise clears m_raster, then, for each
     * texture of the dictionary whose name contains name, stores the texture and its raster
     * (the last such texture stays), and returns whether m_raster is non-null. */
    bool fn_800BCEA8(RwTexDictionary *dict, const char *name);
    /* Returns false at once when m_raster is null. Otherwise it sets the vertices' depth as
     * fn_800BCB2C does, sets both scales to 1, the spacing to 0 and the character size, and gives
     * glyph i the texture coordinates of cell (i % columns, i / columns) of a grid of
     * charWidth by charHeight texel cells in a textureWidth by textureHeight texture, each
     * moved by half a texel. No divisor is checked for zero. It then makes every colour 255
     * (fn_800BCB7C with null) and returns true. */
    bool fn_800BCC54(int textureWidth, int textureHeight, int charWidth, int charHeight,
                     int columns);
    /* Copies the four colours, or makes all sixteen words 255 when colors is null, and then
     * stores the low byte of each word in every glyph's vertices. */
    void fn_800BCB7C(const Color *colors);
    /* Stores 1 / RwIm2DGetNearScreenZ() in the style and RwIm2DGetNearScreenZ() in every
     * vertex's z. The argument is not read. */
    void fn_800BCB2C(float z);
    /* Draws text with its top left corner at (x, y) for align 0 (or any value other than 1 and
     * 2), its top centre there for 1 and its top right corner there for 2. Returns true without
     * drawing when g_isCsdDrawEnabled is false, false when m_raster is null, and true without
     * drawing for an empty string. ':' draws glyph 10, '/' glyph 11, a space draws nothing, and
     * any other character draws glyph (character - '0') when that is not negative; the index has
     * no upper bound check. */
    bool fn_800BC7BC(const char *text, int align, float x, float y);
    /* Sets the two scales (name inferred).
     * Matching workaround: an inline member, because the callers store the scales after calling
     * the shared pointer's operator-> out of line (USA (GUPE8P) 0x80201308), as happens at the
     * inline depth of 1 where the member called through it is inline; two plain stores expand the
     * operator in place. TGiScoreDisplayImpl's UpdateRemainingTime passes one value for both, and
     * ResultTask's DrawItems (0x80202BA0) stores two different values, hence two parameters.
     * folderTargetWindow's SetHorizontalScale and SetupFont agree: they stay calls in their own
     * file, which this compiler does only if they contain a call that could be expanded as well.
     * Revisit if another build has a copy of the member. */
    void SetScale(float scaleX, float scaleY) {
        m_style.scaleX = scaleX;
        m_style.scaleY = scaleY;
    }
    /* Sets the spacing (name inferred).
     * Matching workaround: an inline member for the same reason as SetScale: ResultTask's
     * DrawItems stores the spacing after calling the shared pointer's operator-> out of line
     * (USA (GUPE8P) 0x80201308). */
    void SetSpacing(float spacing) {
        m_style.spacing = spacing;
    }

    /* 0x000 */ RwRaster *m_raster;
    /* 0x004 */ RwTexture *m_texture;
    /* 0x008 */ Style m_style;
    /* 0x058 */ RwIm2DVertex m_vertices[12][4];
    /* 0x4D8 */ float m_charWidth;
    /* 0x4DC */ float m_charHeight;

  private:
    /* Reconstruction safeguards: the native copy contract is unknown (the object keeps pointers
     * to a raster and a texture that it does not release), so copying and assignment are
     * declared private and left undefined. */
    TGiNumberDisplay(const TGiNumberDisplay &);
    TGiNumberDisplay &operator=(const TGiNumberDisplay &);
};
CHECK_SIZEOF(TGiNumberDisplay, 0x4E0);

#endif
