/* RenderWare 2D toolkit fonts: showing strings with outline or texture characters, reading fonts
 * from metrics files or streams, and opening and closing the fonts. */
#include "rw/rt2d.h"
#include <string.h>

static RwFreeList _rt2dFontFreeList;
static RwFreeList _rt2dFontDictNodeFreeList; /* the font dictionary node free list */

RwInt32 lbl_805F1538;

/* Reads the character code at a string position: two bytes for fonts of wide characters */
#define FONTCHARCODE(p) ((p)[0] << highShift | ((p)[lowIndex] & lowMask) << lowShift)

/* Looks up the character of a code, or -1 */
#define FONTCHARINDEX(index, font, code)                                                           \
    do {                                                                                           \
        if ((code) >= rt2dFONTMAPSIZE) {                                                           \
            (index) = (code) - (font)->extMapOffset;                                               \
            if ((index) >= 0 && (index) < (font)->extMapSize) {                                    \
                (index) = (font)->extMap[index];                                                   \
            } else {                                                                               \
                (index) = -1;                                                                      \
            }                                                                                      \
        } else {                                                                                   \
            (index) = (font)->map[code];                                                           \
        }                                                                                          \
    } while (0)

/* Sets up the character code reading for a font's character size */
#define FONTCHARSETUP(font)                                                                        \
    do {                                                                                           \
        if ((font)->flag & rt2dFONTFLAGWIDECHARS) {                                                \
            charSize = 2;                                                                          \
            lowMask = 0xFF;                                                                        \
            lowIndex = 1;                                                                          \
            highShift = 8;                                                                         \
            lowShift = 0;                                                                          \
        } else {                                                                                   \
            charSize = 1;                                                                          \
            lowMask = 0;                                                                           \
            lowIndex = 0;                                                                          \
            highShift = 0;                                                                         \
            lowShift = 0;                                                                          \
        }                                                                                          \
    } while (0)

/* Shows a string with outline characters: each character's path is stroked with the brush in
 * turn */
static Rt2dFont *rt2dFontShowOutline(Rt2dFont *font, const RwChar *string, RwReal height,
                                     RwV2d *anchor, Rt2dBrush *brush) {
    const RwUInt8 *text;

    if (font != NULL) {
        rt2dCharRect *charRects = _rwSListGetArray(font->charRects);
        RwInt32 charSize;
        RwUInt8 lowMask;
        RwInt32 lowIndex;
        RwInt32 highShift;
        RwInt32 lowShift;
        RwInt32 code;

        FONTCHARSETUP(font);
        text = (const RwUInt8 *)string;

        Rt2dCTMPush();
        Rt2dCTMTranslate(anchor->x, anchor->y);
        Rt2dCTMScale(height, height);
        Rt2dCTMTranslate(0.0f, -font->baseline);

        for (code = FONTCHARCODE(text); code > 0; code = FONTCHARCODE(text)) {
            RwInt32 index;

            FONTCHARINDEX(index, font, code);

            text += charSize;
            if (index >= 0) {
                rt2dCharRect *charRect = &charRects[index];

                if (charRect->texture == NULL) {
                    Rt2dPathStroke(charRect->path, brush);
                    Rt2dCTMTranslate(charRect->width + font->intergap, 0.0f);
                }
            }
        }
        Rt2dCTMPop();
    }
    return font;
}

/* Sets a vertex's colour from the brush: interpolated along an edge, or uniform. The uniform
 * colour is read through a pointer to const: through a plain pointer the compiler swaps the
 * registers of green and alpha (r6 and r3 at USA (GUPE8P) 0x80470F64). */
#define BRUSHVERTEXCOLOR(vertex, edge, dedge, t)                                                   \
    do {                                                                                           \
        if (brush->flag & FIELDRGBA) {                                                             \
            RT2DEDGECOLORTO(vertex, brush->edge.col, brush->dedge.col, t, col);                    \
        } else {                                                                                   \
            const RwRGBA *color_ = &brush->colorCache;                                             \
                                                                                                   \
            RwIm3DVertexSetRGBA(vertex, color_->red, color_->green, color_->blue, color_->alpha);  \
        }                                                                                          \
    } while (0)

/* Draws the quads of the characters so far */
#define FLUSHCHARS()                                                                               \
    do {                                                                                           \
        if (numIndices != 0 &&                                                                     \
            RwIm3DTransform(Rt2dGlobals.vertexBuffer, vertex - Rt2dGlobals.vertexBuffer, ltm,      \
                            rwIM3D_VERTEXUV | rwIM3D_NOCLIP) != NULL) {                            \
            RwIm3DRenderIndexedPrimitive(rwPRIMTYPETRILIST, Rt2dGlobals.fontIndices, numIndices);  \
            RwIm3DEnd();                                                                           \
        }                                                                                          \
    } while (0)

/* Shows a string with texture characters: a quad per character, batched while the texture stays
 * the same, coloured across the string by the brush */
static Rt2dFont *rt2dFontShowBitmap(Rt2dFont *font, const RwChar *string, RwReal height,
                                    RwV2d *anchor, Rt2dBrush *brush) {
    RwReal t;
    RwReal x;
    RwReal y;
    RwReal invWidth;
    RwReal layerDepth = Rt2dGlobals.layerDepth;
    RwRGBAReal col;
    RwIm3DVertex *vertex;
    RwTexture *texture;
    RwInt32 numIndices;
    RwInt32 charSize;
    RwUInt8 lowMask;
    RwInt32 lowIndex;
    RwInt32 highShift;
    RwInt32 lowShift;
    rt2dCharRect *charRects;
    const RwUInt8 *text;
    RwMatrix *ltm;
    RwInt32 code;

    if (font != NULL) {
        charRects = _rwSListGetArray(font->charRects);
        FONTCHARSETUP(font);
        text = (const RwUInt8 *)string;

        Rt2dCTMPush();
        Rt2dCTMTranslate(anchor->x, anchor->y);
        Rt2dCTMScale(height, height);
        Rt2dCTMTranslate(0.0f, -font->baseline);
        ltm = _rt2dCTMGet();

        invWidth = 1.0f / Rt2dFontGetStringWidth(font, string, 1.0f);
        t = 0.0f;
        x = 0.0f;
        y = 0.0f;
        vertex = Rt2dGlobals.vertexBuffer;
        texture = NULL;
        numIndices = 0;

        for (code = FONTCHARCODE(text); code > 0; code = FONTCHARCODE(text)) {
            RwInt32 index;

            FONTCHARINDEX(index, font, code);

            text += charSize;
            if (index >= 0) {
                rt2dCharRect *charRect = &charRects[index];

                if (charRect->texture != texture || numIndices > (rt2dFONTMAXQUADS - 1) * 6) {
                    FLUSHCHARS();
                    if (charRect->texture != texture) {
                        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,
                                         (void *)RwTextureGetFilterMode(charRect->texture));
                        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, charRect->texture->raster);
                        texture = charRect->texture;
                    }
                    numIndices = 0;
                    vertex = Rt2dGlobals.vertexBuffer;
                    if (brush->texture != NULL && (brush->flag & FIELDUV)) {
                        brush->flag &= ~FIELDUV;
                    }
                }

                RwIm3DVertexSetPos(vertex, x, y, layerDepth);
                vertex->u = charRect->uvTopLeft.x;
                vertex->v = charRect->uvBottomRight.y;
                BRUSHVERTEXCOLOR(vertex, bottom, dbottom, t * invWidth);
                vertex++;

                RwIm3DVertexSetPos(vertex, x, y + 1.0f, layerDepth);
                vertex->u = charRect->uvTopLeft.x;
                vertex->v = charRect->uvTopLeft.y;
                BRUSHVERTEXCOLOR(vertex, top, dtop, t * invWidth);
                vertex++;

                RwIm3DVertexSetPos(vertex, x + charRect->width, y, layerDepth);
                vertex->u = charRect->uvBottomRight.x;
                vertex->v = charRect->uvBottomRight.y;
                BRUSHVERTEXCOLOR(vertex, bottom, dbottom, (t + charRect->width) * invWidth);
                vertex++;

                RwIm3DVertexSetPos(vertex, x + charRect->width, y + 1.0f, layerDepth);
                vertex->u = charRect->uvBottomRight.x;
                vertex->v = charRect->uvTopLeft.y;
                BRUSHVERTEXCOLOR(vertex, top, dtop, (t + charRect->width) * invWidth);
                vertex++;

                numIndices += 6;
                x += charRect->width + font->intergap;
                t += charRect->width + font->intergap;
            }
        }
        FLUSHCHARS();
        anchor->x += x * height;
        Rt2dCTMPop();
    }
    return font;
}

/* Builds a font's extended map from the codes of its characters at and above 0x80 */
static Rt2dFont *FontCompressIndex(Rt2dFont *font) {
    RwInt32 minCode = 0xFFFF;
    RwInt32 maxCode = 0;
    RwInt32 found = 0;
    RwInt32 i;

    for (i = 0; i < font->numChars; i++) {
        RwInt32 code = Rt2dGlobals.charCodes[i];

        if (code > 0) {
            if (code < minCode) {
                minCode = code;
            }
            if (code > maxCode) {
                maxCode = code;
            }
            found = 1;
        }
    }
    if (found > 0) {
        RwInt16 *extMap =
            RwMalloc((maxCode - minCode + 1) * sizeof(RwInt16), rwMEMHINTDUR_EVENT | rwID_2DPLUGIN);

        if (extMap == NULL) {
            return NULL;
        }
        for (i = 0; i < maxCode - minCode + 1; i++) {
            extMap[i] = -1;
        }
        for (i = 0; i < font->numChars; i++) {
            RwInt32 code = Rt2dGlobals.charCodes[i];

            if (code > 0) {
                extMap[code - minCode] = i;
            }
        }
        font->extMapSize = maxCode - minCode + 1;
        font->extMapOffset = minCode;
        font->extMap = extMap;
    }
    return font;
}

/* Makes room for another code in the character codes, 32 at a time, with unused codes -1. The
 * using function declares newSize and newCodes */
#define GROWCHARCODES(codes)                                                                       \
    do {                                                                                           \
        if (numChars >= Rt2dGlobals.numCharCodes) {                                                \
            RwInt32 j;                                                                             \
                                                                                                   \
            newSize = Rt2dGlobals.numCharCodes + 32;                                               \
            newCodes = RwMalloc(newSize * sizeof(RwInt32), rwMEMHINTDUR_EVENT | rwID_2DPLUGIN);    \
            memcpy(newCodes, codes, Rt2dGlobals.numCharCodes * sizeof(RwInt32));                   \
            for (j = Rt2dGlobals.numCharCodes; j < newSize; j++) {                                 \
                newCodes[j] = -1;                                                                  \
            }                                                                                      \
            if (codes != NULL) {                                                                   \
                RwFree(codes);                                                                     \
            }                                                                                      \
            Rt2dGlobals.charCodes = newCodes;                                                      \
            codes = newCodes;                                                                      \
            Rt2dGlobals.numCharCodes = newSize;                                                    \
        }                                                                                          \
    } while (0)

/* Makes room for 32 more characters when they are used up */
#define GROWCHARRECTS(font)                                                                        \
    do {                                                                                           \
        if (numChars >= maxChars) {                                                                \
            _rwSListGetNewEntries((font)->charRects, 32, rwMEMHINTDUR_EVENT | rwID_2DPLUGIN);      \
            charRects = _rwSListGetArray((font)->charRects);                                       \
            maxChars += 32;                                                                        \
            memset(&charRects[numChars], 0, 32 * sizeof(rt2dCharRect));                            \
        }                                                                                          \
    } while (0)

/* Reads the characters of a metrics file of the first version: a texture with an optional mask,
 * the baseline, then a rectangle of the texture per character */
static Rt2dFont *FontReadMetrics2d1(Rt2dFont *font, RwChar *textureName, void *fp, RwChar *line) {
    RwTexDictionary *oldDict = RwTexDictionaryGetCurrent();
    RwInt32 maxChars;
    RwInt32 numChars;
    RwInt32 newSize;
    RwInt32 *codes;
    RwInt32 *newCodes;
    RwInt16 *map;
    rt2dCharRect *charRects;
    Rt2dFont *result;
    RwInt32 numNames;
    RwChar *maskName;

    RwTexDictionarySetCurrent(Rt2dGlobals.fontTexDictCurrent);
    result = font;
    font->isOutline = FALSE;
    numChars = 0;
    maxChars = font->numChars;
    if (maxChars == 0) {
        maxChars = 0x100;
    }
    codes = Rt2dGlobals.charCodes;
    map = font->map;
    _rwSListGetNewEntries(font->charRects, maxChars, rwMEMHINTDUR_EVENT | rwID_2DPLUGIN);
    charRects = _rwSListGetArray(font->charRects);
    memset(charRects, 0, maxChars * sizeof(rt2dCharRect));

    fn_8047A518(line, 0x100, fp);
    maskName = Rt2dGlobals.fontMaskName;
    numNames = rwsscanf(line, "%s %s\n", textureName, maskName);
    if (numNames == 1 || numNames == 2) {
        RwTexture *texture;

        RwImageSetPath(Rt2dGlobals.fontPath);
        if (numNames == 1) {
            rwsprintf(maskName, "%sm%s", Rt2dGlobals.fontPath, textureName);
            if (RwFexist(maskName)) {
                rwsprintf(maskName, "m%s", textureName);
                texture = RwTextureRead(textureName, maskName);
            } else {
                texture = RwTextureRead(textureName, NULL);
            }
        } else {
            texture = RwTextureRead(textureName, maskName);
        }

        if (texture != NULL) {
            RwInt32 width;
            RwInt32 height;
            RwInt32 baseline;
            RwInt32 code;
            RwInt32 left;
            RwInt32 right;
            RwInt32 top;
            RwInt32 bottom;
            RwReal invWidth;
            RwReal invHeight;

            font->textures[0] = texture;
            width = texture->raster->width;
            height = texture->raster->height;
            fn_8047A518(line, 0x100, fp);
            rwsscanf(line, "%d", &baseline);
            invWidth = 1.0f / width;
            invHeight = 1.0f / height;

            while (result == font && fn_8047A518(line, 0x100, fp) != NULL) {
                if (rwsscanf(line, "%i %i %i %i %i\n", &code, &left, &top, &right, &bottom) == 5) {
                    if (code > 0xFFFF) {
                        result = NULL;
                    } else {
                        rt2dCharRect *charRect;

                        GROWCHARCODES(codes);
                        if (code >= rt2dFONTMAPSIZE) {
                            font->flag |= rt2dFONTFLAGWIDECHARS;
                            codes[numChars] = code;
                        } else {
                            map[code] = numChars;
                        }
                        charRect = &charRects[numChars++];
                        charRect->uvTopLeft.x = (0.5f + left) * invWidth;
                        charRect->uvTopLeft.y = (0.5f + top) * invHeight;
                        charRect->uvBottomRight.x = (0.5f + right) * invWidth;
                        charRect->uvBottomRight.y = (0.5f + bottom) * invHeight;
                        charRect->texture = texture;
                        charRect->width = (RwReal)(right - left) / (RwReal)(bottom - top);
                        charRect->textureIndex = 0;
                        GROWCHARRECTS(font);
                    }
                }
            }
            if (result == font) {
                font->numChars = numChars;
                FontCompressIndex(font);
                if (Rt2dGlobals.charCodes != NULL) {
                    memset(Rt2dGlobals.charCodes, -1, Rt2dGlobals.numCharCodes * sizeof(RwInt32));
                }
                /* the height is from the last top and bottom scanned, possibly from a line that
                 * did not fully match; (sic) they are unset when the file has none */
                font->height = bottom - top;
                font->baseline = baseline / font->height;
                font->intergap = 0.0f;
            }
        } else {
            result = NULL;
        }
    }
    RwTexDictionarySetCurrent(oldDict);
    return result;
}

/* Decodes a UTF-8 character at a string position into code and returns its length, or -1 */
#define UTF8DECODE(string, code, length)                                                           \
    do {                                                                                           \
        if (((string)[0] & 0x80) == 0) {                                                           \
            (code) = (string)[0];                                                                  \
            (length) = 1;                                                                          \
        } else if (((string)[0] & 0xE0) == 0xC0) {                                                 \
            (code) = (((string)[0] & 0x1F) << 6) | ((string)[1] & 0x3F);                           \
            (length) = 2;                                                                          \
        } else if (((string)[0] & 0xF0) == 0xE0) {                                                 \
            (code) =                                                                               \
                (((string)[0] & 0xF) << 12) | (((string)[1] & 0x3F) << 6) | ((string)[2] & 0x3F);  \
            (length) = 3;                                                                          \
        } else if (((string)[0] & 0xF8) == 0xF0) {                                                 \
            (code) = (((string)[0] & 0x7) << 18) | (((string)[1] & 0x3F) << 12) |                  \
                     (((string)[2] & 0x3F) << 6) | ((string)[3] & 0x3F);                           \
            (length) = 4;                                                                          \
        } else if (((string)[0] & 0xFC) == 0xF8) {                                                 \
            (code) = (((string)[0] & 0x3) << 24) | (((string)[1] & 0x3F) << 18) |                  \
                     (((string)[2] & 0x3F) << 12) | (((string)[3] & 0x3F) << 6) |                  \
                     ((string)[4] & 0x3F);                                                         \
            (length) = 5;                                                                          \
        } else if (((string)[0] & 0xFE) == 0xFC) {                                                 \
            (code) = (((string)[0] & 0x1) << 30) | (((string)[1] & 0x3F) << 24) |                  \
                     (((string)[2] & 0x3F) << 18) | (((string)[3] & 0x3F) << 12) |                 \
                     (((string)[4] & 0x3F) << 6) | ((string)[5] & 0x3F);                           \
            (length) = 6;                                                                          \
        } else {                                                                                   \
            (length) = -1;                                                                         \
        }                                                                                          \
    } while (0)

/* Moves the rest of the line, length characters from p, to the start of the buffer and reads
 * more after it */
#define SHIFTLINE()                                                                                \
    do {                                                                                           \
        memcpy(line, p, length + 1);                                                               \
        p = line;                                                                                  \
        if (line[length - 1] == '\n') {                                                            \
            length--;                                                                              \
        }                                                                                          \
        fn_8047A518(&line[length], 0x100 - length, fp);                                            \
    } while (0)

/* Reads the characters of a metrics file of the second version: up to four textures, each with
 * its characters in rows of cells separated by marker pixels, named by UTF-8 text */
static Rt2dFont *FontReadMetrics2d2(Rt2dFont *font, RwChar *textureName, void *fp, RwChar *line) {
    RwImage *image;
    RwInt32 imageWidth;
    RwInt32 imageHeight;
    RwInt32 width;
    RwInt32 height;
    RwChar *maskName;
    RwUInt32 textureIndex;
    RwInt32 code;
    RwInt32 maxChars;
    RwInt32 numChars;
    RwInt32 newSize;
    RwInt32 *codes;
    RwInt32 *newCodes;
    RwInt16 *map;
    rt2dCharRect *charRects;
    RwTexDictionary *oldDict;
    Rt2dFont *result;
    RwChar *p;
    RwUInt32 numNames;

    textureIndex = 0;
    oldDict = RwTexDictionaryGetCurrent();
    RwTexDictionarySetCurrent(Rt2dGlobals.fontTexDictCurrent);
    result = font;
    font->isOutline = FALSE;
    numChars = 0;
    maxChars = font->numChars;
    if (maxChars == 0) {
        maxChars = 0x100;
    }
    codes = Rt2dGlobals.charCodes;
    map = font->map;
    p = NULL;
    _rwSListGetNewEntries(font->charRects, maxChars, rwMEMHINTDUR_EVENT | rwID_2DPLUGIN);
    charRects = _rwSListGetArray(font->charRects);
    memset(charRects, 0, maxChars * sizeof(rt2dCharRect));
    image = NULL;
    imageHeight = 0;
    maskName = Rt2dGlobals.fontMaskName;
    imageWidth = 0;

    while (textureIndex < 4 && fn_8047A518(line, 0x100, fp) != NULL &&
           (numNames = rwsscanf(line, "%s %s\n", textureName, maskName)) != 0) {
        RwTexture *texture;

        if (numNames != 1 && numNames != 2) {
            break;
        }

        RwImageSetPath(Rt2dGlobals.fontPath);
        if (numNames == 1) {
            texture = RwTextureRead(textureName, NULL);
        } else {
            texture = RwTextureRead(textureName, maskName);
        }

        if (texture != NULL) {
            RwRaster *raster;
            RwInt32 baseline;
            RwReal invWidth;
            RwReal invHeight;
            RwInt32 y;
            RwInt32 pixelSize;
            RwInt32 cellHeight;
            RwUInt8 *pixels;

            font->textures[textureIndex] = texture;
            raster = texture->raster;
            width = raster->width;
            height = raster->height;
            if (image != NULL) {
                if (imageWidth != width) {
                    RwImageDestroy(image);
                    image = NULL;
                } else if (imageHeight != height) {
                    RwImageDestroy(image);
                    image = NULL;
                }
            }
            if (image == NULL) {
                image = RwImageCreate(width, height, 32);
                RwImageAllocatePixels(image);
            }
            RwImageSetFromRaster(image, raster);
            imageWidth = width;
            imageHeight = height;
            invWidth = 1.0f / width;
            invHeight = 1.0f / height;
            fn_8047A518(line, 0x100, fp);
            rwsscanf(line, "%d", &baseline);

            /* the cell height: the first row that starts with the marker pixel */
            cellHeight = 0;
            pixels = image->cpPixels;
            pixelSize = image->depth >> 3;
            for (y = 1; y < height; y++) {
                if (memcmp(pixels, pixels + image->stride * y, pixelSize) == 0) {
                    cellHeight = y;
                    break;
                }
            }

            if (cellHeight > 0) {
                for (y = 0; y < height && result == font; y += cellHeight) {
                    RwInt32 x;
                    RwInt32 left = 0;

                    for (x = 1; x < width && result == font; x++) {
                        if (memcmp(pixels, pixels + image->stride * y + x * pixelSize, pixelSize) ==
                            0) {
                            RwInt32 cellWidth = x - left;
                            RwInt32 cellBottom = y + cellHeight;
                            RwInt32 length;

                            /* two adjacent markers end the row */
                            if (cellWidth == 1) {
                                break;
                            }

                            if (p == NULL || *p == '\n' || *p == '\0') {
                                fn_8047A518(line, 0x100, fp);
                                p = line;
                            } else if (p - line >= 0x80) {
                                length = rwstrlen(p);
                                if ((p + length) - line == 0xFFu) {
                                    SHIFTLINE();
                                }
                            } else if (p - line >= 0x80) { /* (sic) */
                                length = rwstrlen(p);
                                SHIFTLINE();
                            }

                            UTF8DECODE(p, code, length);
                            if (length > 0 && code <= 0xFFFF) {
                                rt2dCharRect *charRect;

                                p += length;
                                GROWCHARCODES(codes);
                                if (code >= rt2dFONTMAPSIZE) {
                                    font->flag |= rt2dFONTFLAGWIDECHARS;
                                    codes[numChars] = code;
                                } else {
                                    map[code] = numChars;
                                }
                                charRect = &charRects[numChars++];
                                charRect->uvTopLeft.x = (2.5f + left) * invWidth;
                                charRect->uvTopLeft.y = (2.5f + y) * invHeight;
                                charRect->uvBottomRight.x = (x - 0.5f) * invWidth;
                                charRect->uvBottomRight.y = (cellBottom - 0.5f) * invHeight;
                                charRect->texture = texture;
                                charRect->width =
                                    (RwReal)(cellWidth - 3) / (RwReal)(cellBottom - y - 3);
                                charRect->textureIndex = textureIndex;
                                GROWCHARRECTS(font);
                            } else {
                                textureIndex = 4;
                                result = NULL;
                            }
                            left = x;
                        }
                    }
                }
                p = NULL;
                textureIndex++;
                font->height = cellHeight - 3.0f;
                font->baseline = baseline / font->height;
                font->intergap = 0.0f;
            } else {
                textureIndex = 4;
                result = NULL;
            }
        } else {
            textureIndex = 4;
            result = NULL;
        }
    }
    if (image != NULL) {
        RwImageDestroy(image);
    }
    if (result == font) {
        font->numChars = numChars;
        FontCompressIndex(font);
        if (Rt2dGlobals.charCodes != NULL) {
            memset(Rt2dGlobals.charCodes, -1, Rt2dGlobals.numCharCodes * sizeof(RwInt32));
        }
    }
    RwTexDictionarySetCurrent(oldDict);
    return result;
}

/* Reads the characters of a metrics file of the third version: each named by a UTF-8 line and
 * outlined by path commands between "begin" and "end" */
static Rt2dFont *FontReadMetrics2d3(Rt2dFont *font, RwChar *textureName, void *fp, RwChar *line) {
    Rt2dFont *result;
    Rt2dPath *path;
    RwInt32 code;
    RwInt32 maxChars;
    RwInt32 numChars;
    RwInt32 newSize;
    RwInt32 *codes;
    RwInt32 *newCodes;
    RwInt16 *map;
    rt2dCharRect *charRects;
    RwChar name[128];
    RwReal x[3];
    RwReal y[3];

    font->isOutline = TRUE;
    font->height = 1.0f;
    result = font;
    font->baseline = 0.0f;
    path = NULL;
    font->intergap = 0.0f;
    fn_8047A518(line, 0x100, fp);
    maxChars = font->numChars;
    numChars = 0;
    if (maxChars == 0) {
        maxChars = 0x100;
    }
    codes = Rt2dGlobals.charCodes;
    map = font->map;
    _rwSListGetNewEntries(font->charRects, maxChars, rwMEMHINTDUR_EVENT | rwID_2DPLUGIN);
    charRects = _rwSListGetArray(font->charRects);
    memset(charRects, 0, maxChars * sizeof(rt2dCharRect));

    if (rwsscanf(line, "%[^\n]", name) == 1) {
        code = 0;
        while (result == font && fn_8047A518(line, 0x100, fp) != NULL) {
            if (code == 0) {
                RwInt32 length;

                UTF8DECODE(&line[1], code, length);
                if (length < 0 || code > 0xFFFF) {
                    result = NULL;
                }
            } else if (rwstrcmp(line, "begin\n") == 0) {
                path = Rt2dPathCreate();
                Rt2dPathLock(path);
            } else if (rwstrcmp(line, "end\n") == 0) {
                rt2dCharRect *charRect;

                path = _rt2dPathOptimize(path);
                Rt2dPathUnlock(path);
                GROWCHARCODES(codes);
                if (code >= rt2dFONTMAPSIZE) {
                    font->flag |= rt2dFONTFLAGWIDECHARS;
                    codes[numChars] = code;
                } else {
                    map[code] = numChars;
                }
                charRect = &charRects[numChars++];
                charRect->path = path;
                /* the width is the last x[0] scanned: from a moveto, lineto or curveto line,
                 * possibly one that did not fully match; (sic) it carries over from the previous
                 * glyph and is unset for a first glyph without such lines */
                charRect->width = x[0];
                code = 0;
                path = NULL;
                GROWCHARRECTS(font);
            } else if (path != NULL) {
                if (rwsscanf(line, "moveto %f %f\n", &x[0], &y[0]) == 2) {
                    Rt2dPathMoveto(path, x[0], y[0]);
                } else if (rwsscanf(line, "lineto %f %f\n", &x[0], &y[0]) == 2) {
                    Rt2dPathLineto(path, x[0], y[0]);
                } else if (rwsscanf(line, "curveto %f %f %f %f %f %f\n", &x[0], &y[0], &x[1], &y[1],
                                    &x[2], &y[2]) == 6) {
                    Rt2dPathCurveto(path, x[0], y[0], x[1], y[1], x[2], y[2]);
                } else if (rwstrcmp(line, "closepath\n") == 0) {
                    Rt2dPathClose(path);
                }
            }
        }
    }
    if (result == font) {
        font->numChars = numChars;
        FontCompressIndex(font);
        if (Rt2dGlobals.charCodes != NULL) {
            memset(Rt2dGlobals.charCodes, -1, Rt2dGlobals.numCharCodes * sizeof(RwInt32));
        }
        font->showCB = rt2dFontShowOutline;
    }
    return result;
}

/* Reads the texture characters of a font stream: their rectangles and widths, then the textures
 * by name */
Rt2dFont *fn_80472A60(Rt2dFont *font, RwStream *stream) {
    RwInt32 numTextures;
    RwInt32 i;
    rt2dCharRect *charRects = _rwSListGetArray(font->charRects);

    for (i = 0; i < font->numChars; i++) {
        if (RwStreamReadReal(stream, &charRects[i].uvTopLeft.x, sizeof(RwV2d) * 2) == NULL) {
            return NULL;
        }
        if (RwStreamReadReal(stream, &charRects[i].width, sizeof(RwReal)) == NULL) {
            return NULL;
        }
        if (RwStreamRead(stream, &charRects[i].textureIndex, sizeof(RwInt8)) != sizeof(RwInt8)) {
            return NULL;
        }
        charRects[i].path = NULL;
    }

    if (RwStreamReadInt32(stream, &numTextures, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
    for (i = 0; i < numTextures; i++) {
        RwChar name[32];
        RwTexture *texture;

        if (RwStreamRead(stream, name, sizeof(name)) != sizeof(name)) {
            return NULL;
        }
        texture = RwTextureRead(name, NULL);
        font->textures[i] = texture;
        if (texture == NULL) {
            return NULL;
        }
    }

    for (i = 0; i < font->numChars; i++) {
        charRects[i].texture = font->textures[charRects[i].textureIndex];
        if (charRects[i].texture->raster == NULL) {
            return NULL;
        }
    }
    font->field_0x13C = NULL;
    font->field_0x140 = NULL;
    font->showCB = rt2dFontShowBitmap;
    return font;
}

/* Creates an empty font of texture characters */
static Rt2dFont *FontCreate(void) {
    Rt2dFont *font = RwFreeListAlloc(Rt2dGlobals.fontFreeList, rwMEMHINTDUR_EVENT | rwID_2DFONT);
    RwInt32 i;

    if (font == NULL) {
        return NULL;
    }
    font->isOutline = TRUE;
    font->height = 1.0f;
    font->baseline = 0.0f;
    font->intergap = 0.0f;
    font->flag = 0;
    font->textures[0] = NULL;
    font->textures[1] = NULL;
    font->textures[2] = NULL;
    font->textures[3] = NULL;
    font->extMapSize = 0;
    font->numChars = 0;
    font->extMapOffset = 0;
    font->extMap = NULL;
    font->charRects = _rwSListCreate(sizeof(rt2dCharRect), rwMEMHINTDUR_EVENT | rwID_2DPLUGIN);
    font->showCB = rt2dFontShowBitmap;
    font->field_0x13C = NULL;
    font->field_0x140 = NULL;
    for (i = 0; i < rt2dFONTMAPSIZE; i++) {
        font->map[i] = -1;
    }
    return font;
}

/* Reads the outline characters of a font stream: each one's width and optional path (name inferred;
 * a function of its own in the PS2 release (SLUS-21261), 0x20B6F8) */
static Rt2dFont *FontStreamReadOutlines(Rt2dFont *font, RwStream *stream) {
    rt2dCharRect *charRect = _rwSListGetArray(font->charRects);
    RwInt32 i;

    for (i = 0; i < font->numChars; i++) {
        Rt2dPath *path = NULL;
        RwInt32 type;

        if (RwStreamReadInt32(stream, &type, sizeof(RwInt32)) == NULL) {
            return NULL;
        }
        if (RwStreamReadReal(stream, &charRect->width, sizeof(RwReal)) == NULL) {
            return NULL;
        }
        if (RwStreamReadInt32(stream, &type, sizeof(RwInt32)) == NULL) {
            return NULL;
        }
        if (type == 5) {
            if (!RwStreamFindChunk(stream, rwID_2DPATH, NULL, NULL)) {
                return NULL;
            }
            path = Rt2dPathStreamRead(stream);
            if (RwStreamReadInt32(stream, &type, sizeof(RwInt32)) == NULL) {
                return NULL;
            }
        }
        if (RwStreamReadInt32(stream, &type, sizeof(RwInt32)) == NULL) {
            return NULL;
        }
        charRect->path = path;
        charRect++;
    }
    font->showCB = rt2dFontShowOutline;
    return font;
}

Rt2dFont *fn_80472C14(RwStream *stream) {
    Rt2dFont *font = FontCreate();
    RwInt32 version;
    RwInt32 major;

    if (font == NULL) {
        return NULL;
    }
    if (RwStreamReadInt32(stream, &version, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
    major = (RwUInt32)version >> 24;
    if (major < 1) {
        return NULL;
    }
    if (RwStreamReadInt32(stream, &font->isOutline, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
    if (RwStreamReadReal(stream, &font->height, sizeof(RwReal)) == NULL) {
        return NULL;
    }
    if (RwStreamReadReal(stream, &font->baseline, sizeof(RwReal)) == NULL) {
        return NULL;
    }
    if (RwStreamReadReal(stream, &font->intergap, sizeof(RwReal)) == NULL) {
        return NULL;
    }
    if (RwStreamReadInt32(stream, &font->flag, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
    if (RwStreamReadInt32(stream, &font->extMapOffset, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
    if (RwStreamReadInt32(stream, &font->numChars, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
    if (RwStreamReadInt32(stream, &font->extMapSize, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
    if (font->extMapSize > 0) {
        font->extMap =
            RwMalloc(font->extMapSize * sizeof(RwInt16), rwMEMHINTDUR_EVENT | rwID_2DPLUGIN);
        /* (sic) cleared before the allocation is checked */
        memset(font->extMap, 0, font->extMapSize * sizeof(RwInt16));
        if (font->extMap == NULL) {
            Rt2dFontDestroy(font);
            return NULL;
        }
        if (RwStreamReadInt16(stream, font->extMap, font->extMapSize * sizeof(RwInt16)) == NULL) {
            return NULL;
        }
    }
    if (RwStreamReadInt16(stream, font->map, sizeof(font->map)) == NULL) {
        return NULL;
    }
    _rwSListGetNewEntries(font->charRects, font->numChars, rwMEMHINTDUR_EVENT | rwID_2DPLUGIN);
    memset(_rwSListGetArray(font->charRects), 0, font->numChars * sizeof(rt2dCharRect));

    if (font->isOutline) {
        if (FontStreamReadOutlines(font, stream) == NULL) {
            Rt2dFontDestroy(font);
            font = NULL;
        }
    } else {
        RwTexDictionary *oldDict = RwTexDictionaryGetCurrent();

        RwTexDictionarySetCurrent(Rt2dGlobals.fontTexDictCurrent);
        if (fn_80472A60(font, stream) == NULL) {
            Rt2dFontDestroy(font);
            font = NULL;
        }
        RwTexDictionarySetCurrent(oldDict);
    }
    return font;
}

void _rt2dFontClose(void) {
    rt2dFontDictNode *node = Rt2dGlobals.fontDict;

    while (node != NULL) {
        rt2dFontDictNode *freed;

        RwFree(node->name);
        Rt2dFontDestroy(node->font);
        freed = node;
        node = node->next;
        RwFreeListFree(Rt2dGlobals.fontDictNodeFreeList, freed);
    }
    Rt2dGlobals.fontDict = NULL;

    if (Rt2dGlobals.fontTexDict != NULL) {
        RwTexDictionaryDestroy(Rt2dGlobals.fontTexDict);
    }
    Rt2dGlobals.fontTexDict = NULL;
    Rt2dGlobals.fontTexDictCurrent = NULL;

    RwFreeListDestroy(Rt2dGlobals.fontDictNodeFreeList);
    Rt2dGlobals.fontDictNodeFreeList = NULL;
    RwFreeListDestroy(Rt2dGlobals.fontFreeList);
    Rt2dGlobals.fontFreeList = NULL;

    if (Rt2dGlobals.charCodes != NULL) {
        RwFree(Rt2dGlobals.charCodes);
    }
    Rt2dGlobals.charCodes = NULL;
    if (Rt2dGlobals.fontPath != NULL) {
        RwFree(Rt2dGlobals.fontPath);
    }
    Rt2dGlobals.fontPath = NULL;
    Rt2dGlobals.fontPathSize = 0;
    lbl_805F1538 = FALSE;
}

static RwInt32 _rt2dFontFreeListBlockSize = 8;      /* font free list entries per block */
static RwInt32 _rt2dFontFreeListPreallocBlocks = 1; /* font free list blocks to preallocate */
/* font dictionary node free list entries per block */
static RwInt32 _rt2dFontDictNodeFreeListBlockSize = 16;
/* font dictionary node free list blocks to preallocate */
static RwInt32 _rt2dFontDictNodeFreeListPreallocBlocks = 1;

static Rt2dFont *FontDefaultRead(const RwChar *name);

RwBool _rt2dFontOpen(void) {
    RwImVertexIndex *index;
    RwImVertexIndex i;
    RwInt32 j;

    Rt2dGlobals.fontFreeList = RwFreeListCreateAndPreallocateSpace(
        sizeof(Rt2dFont), _rt2dFontFreeListBlockSize, 4, _rt2dFontFreeListPreallocBlocks,
        &_rt2dFontFreeList, rwMEMHINTDUR_GLOBAL | rwID_2DFONT);
    if (Rt2dGlobals.fontFreeList == NULL) {
        return FALSE;
    }
    Rt2dGlobals.fontDictNodeFreeList = RwFreeListCreateAndPreallocateSpace(
        sizeof(rt2dFontDictNode), _rt2dFontDictNodeFreeListBlockSize, 4,
        _rt2dFontDictNodeFreeListPreallocBlocks, &_rt2dFontDictNodeFreeList,
        rwMEMHINTDUR_GLOBAL | rwID_2DPLUGIN);
    if (Rt2dGlobals.fontDictNodeFreeList == NULL) {
        return FALSE;
    }
    Rt2dGlobals.fontPath =
        RwMalloc(0x51, rwMEMHINTDUR_GLOBAL | rwMEMHINTFLAG_RESIZABLE | rwID_2DPLUGIN);
    if (Rt2dGlobals.fontPath == NULL) {
        return FALSE;
    }
    Rt2dGlobals.fontPathSize = 0x51;
    Rt2dFontSetPath("fonts\\");

    /* two triangles per character quad */
    index = Rt2dGlobals.fontIndices;
    i = 0;
    for (j = 0; j < rt2dFONTMAXQUADS * 6; j += 6) {
        index[j + 0] = i;
        index[j + 1] = i + 2;
        index[j + 2] = i + 3;
        index[j + 3] = i;
        index[j + 4] = i + 3;
        index[j + 5] = i + 1;
        i += 4;
    }

    Rt2dGlobals.fontDict = NULL;
    Rt2dGlobals.fontTexDict = RwTexDictionaryCreate();
    Rt2dGlobals.fontTexDictCurrent = Rt2dGlobals.fontTexDict;
    Rt2dGlobals.charCodes = NULL;
    Rt2dGlobals.numCharCodes = 0;
    Rt2dFontSetReadCallBack(FontDefaultRead);
    lbl_805F1538 = TRUE;
    return TRUE;
}

const RwChar *Rt2dFontSetPath(const RwChar *path) {
    if (path != NULL) {
        RwUInt32 size = rwstrlen(path) + 1;

        if (size > Rt2dGlobals.fontPathSize) {
            RwChar *fontPath =
                RwRealloc(Rt2dGlobals.fontPath, size,
                          rwMEMHINTDUR_GLOBAL | rwMEMHINTFLAG_RESIZABLE | rwID_2DPLUGIN);

            if (fontPath == NULL) {
                return NULL;
            }
            Rt2dGlobals.fontPath = fontPath;
            Rt2dGlobals.fontPathSize = size;
        }
        rwstrcpy(Rt2dGlobals.fontPath, path);
        return path;
    }
    return NULL;
}

RwBool Rt2dFontSetReadCallBack(Rt2dFontReadCallBack readCB) {
    Rt2dGlobals.fontReadCB = readCB;
    return TRUE;
}

RwReal Rt2dFontGetHeight(Rt2dFont *font) {
    RwV2d xStep;
    RwV2d yStep;
    RwV2d origin;

    Rt2dDeviceGetStep(&xStep, &yStep, &origin);
    return font->height * RwV2dLength(&yStep);
}

RwReal Rt2dFontGetStringWidth(Rt2dFont *font, const RwChar *string, RwReal height) {
    RwReal width = 0.0f;
    rt2dCharRect *charRects = _rwSListGetArray(font->charRects);
    RwUInt8 lowMask;
    const RwUInt8 *p;
    RwInt32 charSize;
    RwInt32 index;
    RwInt32 lowIndex;
    RwInt32 highShift;
    RwInt32 lowShift;
    RwInt32 code;

    FONTCHARSETUP(font);
    p = (const RwUInt8 *)string;
    for (code = FONTCHARCODE(p); code > 0; code = FONTCHARCODE(p)) {
        FONTCHARINDEX(index, font, code);

        p += charSize;
        if (index >= 0) {
            rt2dCharRect *charRect = &charRects[index];

            width += charRect->width + font->intergap;
        }
    }
    return width * height;
}

RwBool Rt2dFontDestroy(Rt2dFont *font) {
    if (font != NULL) {
        RwUInt32 i;

        if (font->charRects != NULL) {
            rt2dCharRect *charRects = _rwSListGetArray(font->charRects);

            for (i = 0; i < font->numChars; i++) {
                if (charRects[i].path != NULL) {
                    Rt2dPathDestroy(charRects[i].path);
                    charRects[i].path = NULL;
                }
            }
            _rwSListDestroy(font->charRects);
        }
        font->charRects = NULL;
        if (font->extMap != NULL) {
            RwFree(font->extMap);
        }
        font->extMap = NULL;
        for (i = 0; i < 4; i++) {
            if (font->textures[i] != NULL) {
                RwTextureDestroy(font->textures[i]);
            }
            font->textures[i] = NULL;
        }
        RwFreeListFree(Rt2dGlobals.fontFreeList, font);
        return TRUE;
    }
    return FALSE;
}

/* Opens the metrics file "<name>.met" of the first font path that has it and leaves the file's
 * path in fileName (name inferred; a function of its own in the Xbox release, 0x3064D0) */
static void *FontOpenMetrics(const RwChar *name, RwChar *fileName) {
    RwChar *path = Rt2dGlobals.fontPath;
    RwInt32 length = 0;
    void *fp = NULL;
    RwChar c;

    do {
        c = *path;
        if (c == ';' || c == '\0') {
            fileName[length] = '\0';
            rwstrcat(fileName, name);
            rwstrcat(fileName, ".met");
            fp = RwFopen(fileName, "r");
            length = 0;
        } else {
            fileName[length] = c;
            length++;
        }
        path++;
    } while (c != '\0' && fp == NULL);
    return fp;
}

/* Reads a font's metrics file */
static Rt2dFont *FontDefaultRead(const RwChar *name) {
    Rt2dFont *font = FontCreate();
    RwInt32 pathLength;
    RwChar *fileName;
    RwChar textureName[128];
    RwChar line[256];

    if (font == NULL) {
        return NULL;
    }
    pathLength = rwstrlen(Rt2dGlobals.fontPath);
    fileName = RwMalloc(pathLength + rwstrlen(name) + sizeof(".met"),
                        rwMEMHINTDUR_FUNCTION | rwID_2DPLUGIN);
    if (fileName != NULL) {
        void *fp = FontOpenMetrics(name, fileName);
        Rt2dFont *result = NULL;

        if (fp != NULL) {
            fn_8047A518(line, sizeof(line), fp);
            if (rwstrcmp(line, "METRICS1\n") == 0) {
                result = FontReadMetrics2d1(font, textureName, fp, line);
            } else if (rwstrcmp(line, "METRICS2\n") == 0) {
                result = FontReadMetrics2d2(font, textureName, fp, line);
            } else if (rwstrcmp(line, "METRICS3\n") == 0) {
                result = FontReadMetrics2d3(font, textureName, fp, line);
            }
            RwFclose(fp);
        }
        RwFree(fileName);
        if (result != font) {
            Rt2dFontDestroy(font);
            font = NULL;
        }
    } else {
        Rt2dFontDestroy(font);
        font = NULL;
    }
    return font;
}

Rt2dFont *Rt2dFontRead(const RwChar *name) {
    return Rt2dGlobals.fontReadCB(name);
}

Rt2dFont *Rt2dFontShow(Rt2dFont *font, const RwChar *string, RwReal height, RwV2d *anchor,
                       Rt2dBrush *brush) {
    return font->showCB(font, string, height, anchor, brush);
}

RwInt32 fn_80473D38(Rt2dFont *font, RwInt32 *codes) {
    RwInt32 count = 0;
    RwUInt32 i;

    for (i = 0; i < rt2dFONTMAPSIZE; i++) {
        if (font->map[i] >= 0) {
            codes[count] = i;
            count++;
        }
    }
    for (i = 0; i < font->extMapSize; i++) {
        if (font->extMap[i] >= 0) {
            codes[count] = i + font->extMapOffset;
            count++;
        }
    }
    return count;
}

void fn_80473E8C(RwTexDictionary *dict) {
    Rt2dGlobals.fontTexDictCurrent = dict;
}
