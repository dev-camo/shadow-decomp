#ifndef GAME_GAMEINFO_GINUMBERDISPLAY_H
#define GAME_GAMEINFO_GINUMBERDISPLAY_H

#include <dolphin/types.h>
#include "rw/rwcore.h"
#include "layout_check.h"

/* TGiNumberDisplay: a 0x4E0-byte object that draws a string of digits with 2D immediate mode quads
 * cut from one texture. The class has no virtual functions and its own file holds no strings; its
 * name comes from the type record of the shared_ptr counted base that the TGiCommandWindow file
 * creates for it, "boost::detail::sp_counted_base_impl<TGiNumberDisplay *,
 * boost::checked_deleter<TGiNumberDisplay>>" (USA (GUPE8P) 0x804EC5D4, reached from the vtable that
 * the counted base's constructor at 0x801FF934 stores). It keeps one four-vertex strip for each of
 * twelve glyphs, which the texture holds in a grid: the digits 0 to 9, then ':' and '/'. The
 * in-game displays, the pause screen's target windows, the result screen and the menus draw their
 * numbers with it. The names of its types and members are inferred, and so are the bool return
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

    /* Which part of the text stands at x. An enumeration in the original too: Draw's argument is a
     * word in the GameCube releases (USA (GUPE8P) 0x800BC85C) and a single byte in the PS2 release
     * (SLUS-21261, 0x3D04EC), as the enumerations of the two compilers are. */
    enum Align { ALIGN_LEFT, ALIGN_CENTER, ALIGN_RIGHT };

    /* How a text is drawn: what the callers' tables hold for Draw and for the functions that change
     * the style. One type for the result screen's lines and the pause screen's target windows
     * (inferred: their records have the same members in the same order). */
    struct Layout {
        /* 0x00 */ s32 x;
        /* 0x04 */ s32 y;
        /* 0x08 */ float scaleX;
        /* 0x0C */ float scaleY;
        /* 0x10 */ Color colors[4];
        /* 0x50 */ float depth; /* for SetDepth, which does not read it */
        /* 0x54 */ float spacing;
        /* 0x58 */ Align align;
    };

    /* The settings that the constructor clears with one 0x50-byte memset (the struct's name and
     * its nesting are inferred from that extent). */
    struct Style {
        /* 0x00 */ float scaleX; /* multiplies m_charWidth */
        /* 0x04 */ float scaleY; /* multiplies m_charHeight */
        /* 1 / the vertices' z, without a zero check. The PS2 release (SLUS-21261) and the North
         * American Xbox release copy it into every vertex (0x3D07A4 and 0x28151A). The GameCube's
         * vertices have no member for it, so nothing reads it here. */
        /* 0x08 */ float recipZ;
        /* 0x0C */ float spacing; /* added to the scaled width between characters */
        /* The colours of a glyph's vertices: top left, top right, bottom left, bottom right. */
        /* 0x10 */ Color colors[4];
    };

    /* How the object must be used (from what the functions check and what they do not):
     * - The constructor does not set m_texture, m_charWidth or m_charHeight. FindTexture sets
     *   m_raster, the only thing Draw tests in the object before it draws, without setting the
     *   character size, and the texture coordinates are still 0. So a draw is meaningful only after
     *   FindTexture and then SetupGlyphs have both returned true.
     * - The texture and its raster are borrowed from the dictionary given to FindTexture: no
     *   function of the class adds a reference or releases them, and the destructor is empty.
     *   They must stay alive while the object can draw.
     * - SetupGlyphs divides by textureWidth and textureHeight (as floats) and by columns (as an
     *   integer) without testing them: the caller passes non-zero values. SetDepth divides 1 by
     *   RwIm2DGetNearScreenZ(), which it reads from the render state and does not test either.
     * - Draw passes text to strlen without a null test, so text is a non-null, NUL-terminated
     *   string. Its characters are digits, ':', '/' and spaces. The glyph index is only tested for
     *   being negative (the mapping and the test are at 0x800BC9C0-0x800BCA08 in the USA release,
     *   and the index is used from 0x800BCA0C): ';' gives 11, the glyph of '/', and every character
     *   from '<' (0x3C) to 0xFF gives 12 or more, which is past the twelve glyphs. A character
     *   below '0' other than '/' draws nothing, as a space does.
     *
     * Clears the raster pointer, the style and the vertices. It does not set m_texture or the
     * character size at 0x4D8 and 0x4DC. */
    TGiNumberDisplay();
    ~TGiNumberDisplay();

    /* Returns false at once for a null dictionary. Otherwise clears m_raster, then, for each
     * texture of the dictionary whose name contains name, stores the texture and its raster
     * (the last such texture stays), and returns whether m_raster is non-null. */
    bool FindTexture(RwTexDictionary *dict, const char *name);
    /* Returns false at once when m_raster is null. Otherwise it sets the vertices' depth as
     * SetDepth does, sets both scales to 1, the spacing to 0 and the character size, and gives
     * glyph i the texture coordinates of cell (i % columns, i / columns) of a grid of charWidth by
     * charHeight texel cells in a textureWidth by textureHeight texture, each moved by half a
     * texel. No divisor is checked for zero. It then makes every colour 255 (SetColors with null)
     * and returns true. */
    bool SetupGlyphs(int textureWidth, int textureHeight, int charWidth, int charHeight,
                     int columns);
    /* Copies the four colours, or makes all sixteen words 255 when colors is null, and then
     * stores the low byte of each word in every glyph's vertices. */
    void SetColors(const Color *colors);
    /* Stores RwIm2DGetNearScreenZ() in every vertex's z and its reciprocal in the style. depth is
     * not read. It is the vertices' z in the PS2 release (SLUS-21261), where 0 stands for 0.0001
     * (0x3D0750). The in-game displays pass -2.7, the number that the result screen and the target
     * windows have as their spacing. */
    void SetDepth(float depth);
    /* Draws text with its top at y and its left end, its middle or its right end at x (any value
     * other than ALIGN_CENTER and ALIGN_RIGHT means the left end). Returns true without drawing
     * when g_isCsdDrawEnabled is false, false when m_raster is null, and true without drawing for
     * an empty string. ':' draws glyph 10, '/' glyph 11, a space draws nothing, and any other
     * character draws glyph (character - '0') when that is not negative; the index has no upper
     * bound check. */
    bool Draw(float x, float y, const char *text, Align align);
    /* Sets the two scales (name inferred).
     * Matching workaround: an inline member, because the callers store the scales after calling the
     * shared pointer's operator-> out of line (USA (GUPE8P) 0x80201308), as happens at the inline
     * depth of 1 where the member called through it is inline; two plain stores expand the operator
     * in place. TGiScoreDisplayImpl's UpdateRemainingTime passes one value for both, and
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
CHECK_SIZEOF_GC(TGiNumberDisplay, 0x4E0);
CHECK_SIZEOF_PS2(TGiNumberDisplay, 0xC70);
CHECK_SIZEOF(TGiNumberDisplay::Layout, 0x5C);

#endif
