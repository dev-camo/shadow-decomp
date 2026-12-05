/* UnkDigitFont_800BCF50: draws strings of digits with 2D immediate mode quads cut from one
 * texture. The original file name is unknown (the file holds no strings and the class has no type
 * record), so the unit is named after its first function. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/UnkDigitFont_800BCF50.h"
#include <cstring>

/* A byte that is 1 in the executable's data; TPjsCsd's fn_8003FDF4 draws its project only while
 * it is non-zero. The file that defines it (at 0x805E3780 in the USA release) has no source
 * yet. */
extern u8 lbl_805E3780;

/* Where fn_800BCEA8's callback stores what it finds (names inferred). */
static RwRaster **s_foundRaster;
static RwTexture **s_foundTexture;

static RwTexture *FindTextureCallback(RwTexture *texture, void *data);

UnkDigitFont_800BCF50::UnkDigitFont_800BCF50() {
    m_raster = NULL;
    memset(&m_style, 0, sizeof(m_style));
    memset(m_vertices, 0, sizeof(m_vertices));
}

UnkDigitFont_800BCF50::~UnkDigitFont_800BCF50() {}

bool UnkDigitFont_800BCF50::fn_800BCEA8(RwTexDictionary *dict, const char *name) {
    if (dict != NULL) {
        m_raster = NULL;
        s_foundRaster = &m_raster;
        s_foundTexture = &m_texture;
        fn_8048CBE0(dict, FindTextureCallback, (void *)name);
        return m_raster != NULL;
    }

    return false;
}

/* The callback of fn_800BCEA8's pass over the dictionary's textures (name inferred): data is the
 * name to look for. */
static RwTexture *FindTextureCallback(RwTexture *texture, void *data) {
    if (strstr(texture->name, (const char *)data) != NULL) {
        *s_foundTexture = texture;
        *s_foundRaster = texture->raster;
    }

    return texture;
}

bool UnkDigitFont_800BCF50::fn_800BCC54(int textureWidth, int textureHeight, int charWidth,
                                        int charHeight, int columns) {
    if (m_raster == NULL) {
        return false;
    }

    /* The original expands fn_800BCB2C here. It does not read its argument, so the value that the
     * original passes leaves no trace in the code; 0 is what folderTargetWindow's table passes. */
    fn_800BCB2C(0.0f);

    m_style.scaleX = 1.0f;
    m_style.scaleY = 1.0f;
    m_style.spacing = 0.0f;
    m_charWidth = charWidth;
    m_charHeight = charHeight;

    for (int i = 0; i < 12; i++) {
        int column = i % columns;
        int row = i / columns;
        RwIm2DVertex *vertices = m_vertices[i];
        float u0 = (column * charWidth + 0.5f) / textureWidth;
        float u1 = ((column + 1) * charWidth + 0.5f) / textureWidth;
        float v0 = (row * charHeight + 0.5f) / textureHeight;
        float v1 = ((row + 1) * charHeight + 0.5f) / textureHeight;

        vertices[0].u = u0;
        vertices[1].u = u1;
        vertices[2].u = u0;
        vertices[3].u = u1;
        vertices[0].v = v0;
        vertices[1].v = v0;
        vertices[2].v = v1;
        vertices[3].v = v1;
    }

    fn_800BCB7C(NULL);
    return true;
}

void UnkDigitFont_800BCF50::fn_800BCB7C(const Color *colors) {
    if (colors != NULL) {
        for (int i = 0; i < 4; i++) {
            m_style.colors[i].red = colors[i].red;
            m_style.colors[i].green = colors[i].green;
            m_style.colors[i].blue = colors[i].blue;
            m_style.colors[i].alpha = colors[i].alpha;
        }
    } else {
        for (int i = 0; i < 4; i++) {
            m_style.colors[i].red = 255;
            m_style.colors[i].green = 255;
            m_style.colors[i].blue = 255;
            m_style.colors[i].alpha = 255;
        }
    }

    for (int i = 0; i < 12; i++) {
        for (int j = 0; j < 4; j++) {
            m_vertices[i][j].emissiveColor.red = m_style.colors[j].red;
            m_vertices[i][j].emissiveColor.green = m_style.colors[j].green;
            m_vertices[i][j].emissiveColor.blue = m_style.colors[j].blue;
            m_vertices[i][j].emissiveColor.alpha = m_style.colors[j].alpha;
        }
    }
}

void UnkDigitFont_800BCF50::fn_800BCB2C(float z) {
    float nearZ = RwIm2DGetNearScreenZ();
    m_style.field_0x8 = 1.0f / nearZ;

    for (int i = 0; i < 12; i++) {
        for (int j = 0; j < 4; j++) {
            m_vertices[i][j].z = nearZ;
        }
    }
}

bool UnkDigitFont_800BCF50::fn_800BC7BC(const char *text, int align, float x, float y) {
    if (!lbl_805E3780) {
        return true;
    }

    if (m_raster == NULL) {
        return false;
    }

    int length = strlen(text);

    if (length <= 0) {
        return true;
    }

    float width = m_charWidth * m_style.scaleX;
    /* The original multiplies the scaled height by a value that is always 1 and that the compiler
     * does not fold, as it would a literal factor; the name of this local is inferred. */
    float heightFactor = 1.0f;
    float height = heightFactor * (m_charHeight * m_style.scaleY);
    float total = width * length + m_style.spacing * (length - 1);
    float offset;

    switch (align) {
    case 1:
        offset = -total / 2.0f;
        break;
    case 2:
        offset = -total;
        break;
    default:
        offset = 0.0f;
        break;
    }

    int cullMode;
    int textureFilter;
    int zTestEnable;
    int zWriteEnable;

    RwRenderStateGet(rwRENDERSTATECULLMODE, &cullMode);
    RwRenderStateGet(rwRENDERSTATETEXTUREFILTER, &textureFilter);
    RwRenderStateGet(rwRENDERSTATEZTESTENABLE, &zTestEnable);
    RwRenderStateGet(rwRENDERSTATEZWRITEENABLE, &zWriteEnable);
    RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLNONE);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)rwFILTERLINEAR);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, m_raster);

    for (int i = 0; i < length; i++, text++) {
        int glyph;
        u8 character = *text;

        switch (character) {
        case ':':
            glyph = 10;
            break;
        case '/':
            glyph = 11;
            break;
        case ' ':
            glyph = -1;
            break;
        default:
            glyph = character - '0';
            break;
        }

        if (glyph >= 0) {
            RwIm2DVertex *vertices = m_vertices[glyph];
            vertices[0].x = x + offset;
            vertices[1].x = width + (x + offset);
            vertices[2].x = x + offset;
            vertices[3].x = width + (x + offset);
            vertices[0].y = y;
            vertices[1].y = y;
            vertices[2].y = y + height;
            vertices[3].y = y + height;
            RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);
        }

        offset += width + m_style.spacing;
    }

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)cullMode);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)textureFilter);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)zTestEnable);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)zWriteEnable);
    return true;
}
