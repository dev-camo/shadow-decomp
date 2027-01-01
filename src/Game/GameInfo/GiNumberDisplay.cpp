/* TGiNumberDisplay (class name from the type record of its shared_ptr counted base; see the
 * header): draws strings of digits with 2D immediate mode quads cut from one texture. File name
 * inferred from the class, without its T (see VehicleCar.cpp); the file holds no strings.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/GameInfo/GiNumberDisplay.h"
#include "Game/System/TPjsCsd.h"
#include <cstring>
#include <cstdint>

/* Where FindTexture's callback stores what it finds (names inferred). */
static RwRaster **s_foundRaster;
static RwTexture **s_foundTexture;

static RwTexture *FindTextureCallback(RwTexture *texture, void *data);

TGiNumberDisplay::TGiNumberDisplay() {
    m_raster = NULL;
    memset(&m_style, 0, sizeof(m_style));
    memset(m_vertices, 0, sizeof(m_vertices));
}

TGiNumberDisplay::~TGiNumberDisplay() {}

bool TGiNumberDisplay::FindTexture(RwTexDictionary *dict, const char *name) {
    if (dict) {
        m_raster = NULL;
        s_foundRaster = &m_raster;
        s_foundTexture = &m_texture;
        RwTexDictionaryForAllTextures(dict, FindTextureCallback, (void *)name);
        return m_raster != NULL;
    }

    return false;
}

/* The callback of FindTexture's pass over the dictionary's textures (name inferred): data is the
 * name to look for. */
static RwTexture *FindTextureCallback(RwTexture *texture, void *data) {
    if (strstr(texture->name, (const char *)data)) {
        *s_foundTexture = texture;
        *s_foundRaster = texture->raster;
    }

    return texture;
}

bool TGiNumberDisplay::SetupGlyphs(int textureWidth, int textureHeight, int charWidth,
                                   int charHeight, int columns) {
    if (m_raster == NULL) {
        return false;
    }

    /* SetDepth is expanded here and does not read its argument. The PS2 release (SLUS-21261), where
     * it does, has the code for 0 here: the depth 0.0001 that 0 stands for, and its reciprocal
     * 10000 (0x3D08E4). */
    SetDepth(0.0f);

    m_style.scaleX = 1.0f;
    m_style.scaleY = 1.0f;
    m_style.spacing = 0.0f;
    m_charWidth = charWidth;
    m_charHeight = charHeight;

    for (int i = 0; i < 12; i++) {
        RwIm2DVertex *vertices = m_vertices[i];
        int column = i % columns;
        int row = i / columns;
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

    SetColors(NULL);
    return true;
}

void TGiNumberDisplay::SetColors(const Color *colors) {
    if (colors) {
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
            RwIm2DVertexSetIntRGBA(&m_vertices[i][j], m_style.colors[j].red,
                                   m_style.colors[j].green, m_style.colors[j].blue,
                                   m_style.colors[j].alpha);
        }
    }
}

void TGiNumberDisplay::SetDepth(float depth) {
    float nearZ = RwIm2DGetNearScreenZ();
    m_style.recipZ = 1.0f / nearZ;

    for (int i = 0; i < 12; i++) {
        for (int j = 0; j < 4; j++) {
            m_vertices[i][j].z = nearZ;
            RwIm2DVertexSetRecipCameraZ(&m_vertices[i][j], m_style.recipZ);
        }
    }
}

bool TGiNumberDisplay::Draw(float x, float y, const char *text, Align align) {
    if (!g_isCsdDrawEnabled) {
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
    /* Always 1 here, but the original multiplies by it: the compiler does not fold it, as it would
     * a literal factor. In the PS2 release (SLUS-21261) it is 8/7 when the refresh rate is 50, and
     * y is multiplied by it too (0x3D04C0-0x3D04E4). The name is inferred. */
    float heightFactor = 1.0f;
    float height = heightFactor * (m_charHeight * m_style.scaleY);
    float total = width * length + m_style.spacing * (length - 1);
    float offset;

    switch (align) {
    case ALIGN_CENTER:
        offset = -total / 2.0f;
        break;
    case ALIGN_RIGHT:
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
    RwRenderStateSet(rwRENDERSTATECULLMODE,
                     reinterpret_cast<void *>(std::uintptr_t(rwCULLMODECULLNONE)));
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,
                     reinterpret_cast<void *>(std::uintptr_t(rwFILTERLINEAR)));
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, reinterpret_cast<void *>(std::uintptr_t(FALSE)));
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, reinterpret_cast<void *>(std::uintptr_t(FALSE)));
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, m_raster);

    for (int i = 0; i < length; i++) {
        int glyph;
        u8 character = text[i];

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
    RwRenderStateSet(rwRENDERSTATECULLMODE, reinterpret_cast<void *>(std::uintptr_t(cullMode)));
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,
                     reinterpret_cast<void *>(std::uintptr_t(textureFilter)));
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE,
                     reinterpret_cast<void *>(std::uintptr_t(zTestEnable)));
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,
                     reinterpret_cast<void *>(std::uintptr_t(zWriteEnable)));
    return true;
}
