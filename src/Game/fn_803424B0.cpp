#include "Game/fn_803424B0.h"
#include "Game/UnkGlobal_8057D6A0.h"

/* The colour of new text (white). */
static const RwRGBA s_white = {255, 255, 255, 255};

/* The glyph of the character c, or null when c is below ' ' or past the glyph table (name
 * inferred; an inline helper, see fn_80342960 and fn_80342B94). The test lets c reach
 * m_glyphCount + ' ', one past the table. */
static inline const UnkStaffRollGlyph_80341CD4 *GetGlyph(const UnkStaffRollFont_80342E00 *font,
                                                         u32 c) {
    if (c >= ' ' && c <= font->m_glyphCount + ' ') {
        return &font->m_glyphs[c - ' '];
    }
    return NULL;
}

UnkStaffRollFont_80342E00::UnkStaffRollFont_80342E00(const UnkStaffRollState_80342244 *roll,
                                                     RwTexDictionary *dict) {
    const UnkStaffRollData_80341CD4 *data = roll->data;
    m_baseScale = data->scale;
    m_scale = m_baseScale;
    m_spacing = data->spacing;
    m_glyphs = data->glyphs;
    m_glyphCount = data->glyphCount;
    m_dict = dict;
    m_texelU = 0.0f;
    m_texelV = 0.0f;
    for (u32 i = 0; i < 4; i++) {
        m_vertices[i].z = 0.1f;
        m_vertices[i].emissiveColor.red = s_white.red;
        m_vertices[i].emissiveColor.green = s_white.green;
        m_vertices[i].emissiveColor.blue = s_white.blue;
        m_vertices[i].emissiveColor.alpha = s_white.alpha;
    }
    m_y = 0;
    m_x = 0;
}

UnkStaffRollFont_80342E00::~UnkStaffRollFont_80342E00() {}

void UnkStaffRollFont_80342E00::fn_80342DB8(int x, int y) {
    m_x = x;
    m_y = y;
}

void UnkStaffRollFont_80342E00::fn_80342D7C(const RwRGBA *color) {
    for (u32 i = 0; i < 4; i++) {
        m_vertices[i].emissiveColor.red = color->red;
        m_vertices[i].emissiveColor.green = color->green;
        m_vertices[i].emissiveColor.blue = color->blue;
        m_vertices[i].emissiveColor.alpha = color->alpha;
    }
}

void UnkStaffRollFont_80342E00::fn_80342CDC() {
    RwTexture *texture = RwTexDictionaryFindNamedTexture(m_dict, "font");
    if (texture != NULL) {
        RwRaster *raster = texture->raster;
        m_texelU = 1.0f / raster->width;
        m_texelV = 1.0f / raster->height;
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
    }
}

/* The text of a line may contain escapes: "%%" draws '%', "%C" followed by one byte that is not
 * checked and three digit pairs sets the colour (see ReadHexPair) and "%S" followed by a sign and
 * a digit sets the scale. "%C" always skips its seven bytes, so the text must hold all of them. */
void UnkStaffRollFont_80342E00::fn_80342B94(const UnkStaffRollLine_80341CD4 *line) {
    m_scale = m_baseScale;
    int x = line->x + m_x;
    if (line->kind != 2) {
        char *text = line->text;
        int y;
        /* A space advances by the width of the ' ' glyph, which must exist (unchecked). */
        int space = m_spacing + (int)(m_scale * GetGlyph(this, ' ')->width);
        y = line->y + m_y;
        while (*text != '\0') {
            if (*text == ' ') {
                x += space;
            } else if (*text == '%' && *++text != '%') {
                text = fn_803424B0(text);
                continue;
            } else {
                fn_80342960(&x, y, *text);
                x += m_spacing;
            }
            text++;
        }
    } else {
        fn_80342794(x, line->y + m_y, line->text);
    }
}

void UnkStaffRollFont_80342E00::fn_80342960(int *x, int y, u8 c) {
    /* The caller passes the byte as loaded; the lookup sign-extends it, so bytes 0x80 to 0xFF
     * become large values that fail the range test and draw nothing. */
    const UnkStaffRollGlyph_80341CD4 *glyph = GetGlyph(this, static_cast<s8>(c));
    if (glyph != NULL) {
        int width = glyph->width * m_scale;
        int right = *x + width;
        int height = glyph->height * m_scale;
        float left = glyph->x * m_texelU;
        float top = glyph->y * m_texelV;
        float texRight = m_texelU * (glyph->x + glyph->width);
        float texBottom = m_texelV * (glyph->y + glyph->height);
        m_vertices[0].x = *x;
        m_vertices[0].y = y - height;
        m_vertices[0].u = left;
        m_vertices[0].v = top;
        m_vertices[1].x = *x;
        m_vertices[1].y = y;
        m_vertices[1].u = left;
        m_vertices[1].v = texBottom;
        m_vertices[2].x = right;
        m_vertices[2].y = y - height;
        m_vertices[2].u = texRight;
        m_vertices[2].v = top;
        m_vertices[3].x = right;
        m_vertices[3].y = y;
        m_vertices[3].u = texRight;
        m_vertices[3].v = texBottom;
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_vertices, 4);
        *x = right;
    }
}

/* Draws the logo texture ("segalogo_j" in the JP area, else "segalogo_e") at its own size,
 * restoring the texture render state afterwards; nothing when the dictionary does not hold it. */
void UnkStaffRollFont_80342E00::fn_80342794(int x, int y, const char *text) {
    const char *name;
    switch (lbl_8057D6A0.field_0x38.area) {
    case AREA_JP:
        name = "segalogo_j";
        break;
    default:
        name = "segalogo_e";
        break;
    }
    RwTexture *texture = RwTexDictionaryFindNamedTexture(m_dict, name);
    if (texture != NULL) {
        RwRaster *raster = texture->raster;
        float left = x;
        float right = x + raster->width;
        float top = y;
        float bottom = y + raster->height;
        void *oldRaster;
        RwRenderStateGet(rwRENDERSTATETEXTURERASTER, &oldRaster);
        m_vertices[0].x = left;
        m_vertices[0].y = top;
        m_vertices[0].u = 0.0f;
        m_vertices[0].v = 0.0f;
        m_vertices[1].x = left;
        m_vertices[1].y = bottom;
        m_vertices[1].u = 0.0f;
        m_vertices[1].v = 1.0f;
        m_vertices[2].x = right;
        m_vertices[2].y = top;
        m_vertices[2].u = 1.0f;
        m_vertices[2].v = 0.0f;
        m_vertices[3].x = right;
        m_vertices[3].y = bottom;
        m_vertices[3].u = 1.0f;
        m_vertices[3].v = 1.0f;
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_vertices, 4);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, oldRaster);
    }
}

char *UnkStaffRollFont_80342E00::fn_803424B0(char *text) {
    switch (*text++) {
    case 'C': {
        u32 alpha = m_vertices[0].emissiveColor.alpha;
        u8 red = ReadHexPair(text + 1);
        u8 green = ReadHexPair(text + 3);
        u8 blue = ReadHexPair(text + 5);
        text += 7;
        for (u32 i = 0; i < 4; i++) {
            m_vertices[i].emissiveColor.red = red;
            m_vertices[i].emissiveColor.green = green;
            m_vertices[i].emissiveColor.blue = blue;
            m_vertices[i].emissiveColor.alpha = alpha;
        }
        break;
    }
    case 'S':
        if (*text == '+' || *text == '-') {
            float sign;
            if (*text == '+') {
                sign = 1.0f;
            } else {
                sign = -1.0f;
            }
            if (text[1] >= '0' && text[1] <= '9') {
                m_scale = m_baseScale * (1.0f + 0.1f * (sign * (text[1] - '0')));
            }
            text += 2;
        }
        break;
    }
    return text;
}

/* The function has no copy in the GameCube releases; fn_803424B0 expands it three times. The PS2
 * release (SLUS-21261) has it at 0x64D8E0.
 * @bug Both iterations read the first digit, and the high one is shifted by 8 instead of 4. The
 * callers keep the low byte, so a pair counts as its first digit alone (0 to 15). A character
 * that is not a hex digit counts as 0. */
int UnkStaffRollFont_80342E00::ReadHexPair(char *text) {
    int digits[2] = {0, 0};
    for (u32 i = 0; i < 2; i++) {
        if (*text >= '0' && *text <= '9') {
            digits[i] = *text - '0';
        } else if (*text >= 'a' && *text <= 'f') {
            digits[i] = *text - 'a' + 10;
        } else if (*text >= 'A' && *text <= 'F') {
            digits[i] = *text - 'A' + 10;
        }
    }
    return digits[0] << 8 | digits[1];
}
