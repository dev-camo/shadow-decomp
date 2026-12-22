/* csdMotionPalette.cpp (original name from the library's allocation calls): builds the runtime
 * entries of a scene's layers (MotionPalette.h) from the scene's file data. Function names are
 * inferred. Definitions are in reverse address order (deferred inlining emits the last definition
 * first). */
#include "Game/CSD/MotionPalette.h"
#include "Game/CSD/Screen.h"
#include "Game/CSD/csdAccess.h"
#include "Game/CSD/csdBase.h"
/* Matching workaround: <cmath> is included as in csdAccess.cpp. BuildTextEntry and InitPalette
 * address each of their .rodata constants separately. */
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace Chao {
namespace CSD {

static MatrixValue *s_pMatrixPool;
static int s_matrixPoolSize;
static int s_matrixPoolUsed;

static int CompareCharacterCode(const void *a, const void *b) {
    s32 codeA = static_cast<const FontCharacter *>(a)->code;
    s32 codeB = static_cast<const FontCharacter *>(b)->code;

    if (codeA < codeB) {
        return -1;
    }
    return codeA > codeB;
}

u32 GetPaletteSize(const SceneData *scene) {
    int entryCount = 0;

    for (int i = 0; i < scene->layerCount; i++) {
        entryCount += scene->layers[i].elementCount;
    }
    return sizeof(MotionPalette) + scene->layerCount * sizeof(MotionPaletteLayer) +
           entryCount * sizeof(MotionPaletteEntry);
}

void InitPalette(MotionPalette *palette, const SceneData *scene, const FontList *fonts) {
    int entryBase = 0;

    palette->layerCount = scene->layerCount;
    palette->layers = reinterpret_cast<MotionPaletteLayer *>(palette + 1);
    for (int i = 0; i < palette->layerCount; i++) {
        palette->layers[i].entryCount = scene->layers[i].elementCount;
        palette->layers[i].entries = reinterpret_cast<MotionPaletteEntry *>(
            reinterpret_cast<u8 *>(palette) + sizeof(MotionPalette) +
            palette->layerCount * sizeof(MotionPaletteLayer) +
            entryBase * sizeof(MotionPaletteEntry));
        for (int j = 0; j < palette->layers[i].entryCount; j++) {
            ResetEntry(&palette->layers[i].entries[j]);
            palette->layers[i].entries[j].layer = &palette->layers[i];
        }
        entryBase += scene->layers[i].elementCount;
        palette->layers[i].field_0x8 = 0;
        palette->layers[i].palette = palette;
    }

    palette->field_0x8 = 0;
    palette->lastFrame = -1.0f;
    palette->lastFrameStep = 1.0f;
    palette->lastParent = NULL;
    palette->field_0x30 = 0;
    palette->lastMotion = NULL;
    palette->matrixPool = NULL;

    int matrixCount = CountPaletteMatrices(palette, scene);
    if (matrixCount > 0) {
        palette->matrixPool = static_cast<MatrixValue *>(
            Alloc(matrixCount * sizeof(MatrixValue), __FILE__, __LINE__));
    }
    s_pMatrixPool = palette->matrixPool;
    s_matrixPoolSize = matrixCount;
    s_matrixPoolUsed = 0;
    BuildPalette(palette, scene, fonts);
    s_pMatrixPool = NULL;
}
static void BuildLayer(MotionPaletteLayer *layer, const LayerData *src, const SceneData *scene,
                       const FontList *fonts);

void BuildPalette(MotionPalette *palette, const SceneData *scene, const FontList *fonts) {
    f32 width;
    f32 height;
    f32 x;
    f32 y;

    for (int i = 0; i < scene->layerCount; i++) {
        BuildLayer(&palette->layers[i], &scene->layers[i], scene, fonts);
    }
    GetScreenSizeA(&width, &height);
    palette->screenSizeA[0] = width;
    palette->screenSizeA[1] = height;
    GetScreenSizeB(&width, &height);
    palette->screenSizeB[0] = width;
    palette->screenSizeB[1] = height;
    GetScaledScreenOffsetA(&x, &y);
    palette->screenOffsetA[0] = x;
    palette->screenOffsetA[1] = y;
}

static void BuildEntries(MotionPaletteLayer *layer, int index, const LayerData *src,
                         MotionPaletteEntry *parent, const SceneData *scene, const FontList *fonts);

static void BuildLayer(MotionPaletteLayer *layer, const LayerData *src, const SceneData *scene,
                       const FontList *fonts) {
    if (src->rootIndex >= 0) {
        BuildEntries(layer, src->rootIndex, src, NULL, scene, fonts);
    }
}

static void BuildQuadEntry(MotionPaletteEntry *entry, const ElementData *element);
static void BuildTextEntry(MotionPaletteEntry *entry, const ElementData *element,
                           const SceneData *scene, const FontList *fonts);

void BuildEntry(MotionPaletteEntry *entry, const ElementData *element, const SceneData *scene,
                const FontList *fonts) {
    switch (element->type) {
    case 0:
        BuildQuadEntry(entry, element);
        break;
    case 1:
        BuildQuadEntry(entry, element);
        break;
    case 2:
        BuildTextEntry(entry, element, scene, fonts);
        break;
    }
}

static void BuildQuadEntry(MotionPaletteEntry *entry, const ElementData *element) {
    if (entry->textures != NULL) {
        if (entry->ownsVertices) {
            Free(entry->vertices);
        } else {
            entry->vertices = NULL;
            entry->drawVertices = NULL;
            entry->textures = NULL;
        }
    }
    entry->vertices = entry->quadVertices;
    entry->drawVertices = entry->quadDrawVertices;
    entry->textures = &entry->quadTexture;
    entry->ownsVertices = 0;
    entry->quadCount = 1;

    Vertex *vertices = entry->vertices;
    vertices[0].position = element->corners[0];
    vertices[1].position = element->corners[1];
    vertices[2].position = element->corners[2];
    vertices[3].position = element->corners[3];
    for (int i = 0; i < 4; i++) {
        ToScreenB(&vertices[i].position.x, &vertices[i].position.y);
    }

    entry->channels.named.pattern = -100000.0f;
    entry->flags = 0;
    entry->field_0x140 = 0;
}

/* Shift JIS lead bytes: 0x81-0x9F and 0xE0-0xF5. */
static inline int IsShiftJisLeadByte(u8 c) {
    u8 folded = c ^ 0x20;
    if (folded >= 0xA1 && folded <= 0xD5) {
        return 1;
    }
    return 0;
}

static void BuildTextEntry(MotionPaletteEntry *entry, const ElementData *element,
                           const SceneData *scene, const FontList *fonts) {
    if (fonts == NULL) {
        return;
    }
    if (fonts->fonts == NULL) {
        return;
    }
    if (entry->textures != NULL) {
        if (entry->ownsVertices) {
            if (entry->vertices != NULL) {
                Free(entry->vertices);
                entry->vertices = NULL;
            }
        } else {
            entry->vertices = NULL;
            entry->drawVertices = NULL;
            entry->textures = NULL;
        }
    }

    const char *text = element->text;
    const char *fontName = element->fontName;
    if (entry->text != NULL) {
        text = entry->text;
    }
    if (entry->fontName != NULL) {
        fontName = entry->fontName;
    }
    int fontIndex = FindNameIndex(fonts->names, fonts->count, fontName);
    Font *font = &fonts->fonts[fontIndex];
    int length = strlen(text);
    if (length <= 0) {
        return;
    }

    f32 spacing = 0.0f;
    if (element->field_0x0 >= 1) {
        if (entry->charSpacing <= -1000000.0f) {
            spacing = element->charSpacing;
        } else {
            spacing = entry->charSpacing;
        }
    }

    int i;
    const u8 *source = reinterpret_cast<const u8 *>(text);
    f32 cursor = 0.0f;
    f32 height = element->corners[1].y - element->corners[0].y;
    f32 glyphWidth = 16.0f;
    f32 glyphHeight = 16.0f;
    FromScreenB(&glyphWidth, &glyphHeight);

    /* Per character: four vertices, four drawing vertices and a texture index. */
    u8 *block = static_cast<u8 *>(
        Alloc(length * sizeof(s32) + length * (8 * sizeof(Vertex)), __FILE__, __LINE__));
    entry->vertices = reinterpret_cast<Vertex *>(block);
    entry->drawVertices = reinterpret_cast<Vertex *>(block + length * (4 * sizeof(Vertex)));
    entry->textures = reinterpret_cast<s32 *>(block + length * (8 * sizeof(Vertex)));
    entry->ownsVertices = 1;

    Vertex *vertices = entry->vertices;
    int quadCount = 0;
    int vertex = 0; /* the quad's first vertex */
    for (i = 0; i < length; i++) {
        u8 c = *source;
        int code;
        if (IsShiftJisLeadByte(c)) {
            code = ((c << 8) & 0xFF00) | *++source;
            i++;
        } else {
            code = c;
        }
        source++;
        FontCharacter key;
        key.code = code;
        key.glyph = -1;
        FontCharacter *found =
            static_cast<FontCharacter *>(bsearch(&key, font->characters, font->characterCount,
                                                 sizeof(FontCharacter), CompareCharacterCode));
        int glyph = found != NULL ? found->glyph : -1;

        if (glyph < 0) {
            /* No glyph: an untextured quad of the default size. */
            entry->textures[quadCount] = -1;
            f32 scale = glyphHeight / height;
            vertices[vertex + 0].position.x = element->corners[0].x + cursor;
            vertices[vertex + 0].position.y = element->corners[0].y * scale;
            vertices[vertex + 0].color = entry->channels.named.colors[0];
            vertices[vertex + 0].texCoord.u = 0.0f;
            vertices[vertex + 0].texCoord.v = 0.0f;
            vertices[vertex + 1].position.x = element->corners[0].x + cursor;
            vertices[vertex + 1].position.y = element->corners[1].y * scale;
            vertices[vertex + 1].color = entry->channels.named.colors[1];
            vertices[vertex + 1].texCoord.u = 0.0f;
            vertices[vertex + 1].texCoord.v = 0.0f;
            vertices[vertex + 2].position.x = element->corners[0].x + cursor + glyphWidth;
            vertices[vertex + 2].position.y = element->corners[2].y * scale;
            vertices[vertex + 2].color = entry->channels.named.colors[2];
            vertices[vertex + 2].texCoord.u = 0.0f;
            vertices[vertex + 2].texCoord.v = 0.0f;
            vertices[vertex + 3].position.x = element->corners[0].x + cursor + glyphWidth;
            vertices[vertex + 3].position.y = element->corners[3].y * scale;
            vertices[vertex + 3].color = entry->channels.named.colors[3];
            vertices[vertex + 3].texCoord.u = 0.0f;
            vertices[vertex + 3].texCoord.v = 0.0f;
            cursor += glyphWidth + spacing;
            quadCount++;
            vertex += 4;
        } else {
            GlyphData *data = &scene->glyphs[glyph];
            entry->textures[quadCount] = data->texture;
            TextureSize *size = &scene->textureSizes[data->texture];
            f32 characterWidth = size->width;
            f32 characterHeight = size->height;
            characterWidth *= data->corner[1].u - data->corner[0].u;
            characterHeight *= data->corner[1].v - data->corner[0].v;
            f32 scale = characterHeight / height;
            vertices[vertex + 0].position.x = element->corners[0].x + cursor;
            vertices[vertex + 0].position.y = element->corners[0].y * scale;
            vertices[vertex + 0].color = entry->channels.named.colors[0];
            vertices[vertex + 0].texCoord.u = data->corner[0].u;
            vertices[vertex + 0].texCoord.v = data->corner[0].v;
            vertices[vertex + 1].position.x = element->corners[0].x + cursor;
            vertices[vertex + 1].position.y = element->corners[1].y * scale;
            vertices[vertex + 1].color = entry->channels.named.colors[1];
            vertices[vertex + 1].texCoord.u = data->corner[0].u;
            vertices[vertex + 1].texCoord.v = data->corner[1].v;
            vertices[vertex + 2].position.x = element->corners[0].x + cursor + characterWidth;
            vertices[vertex + 2].position.y = element->corners[2].y * scale;
            vertices[vertex + 2].color = entry->channels.named.colors[2];
            vertices[vertex + 2].texCoord.u = data->corner[1].u;
            vertices[vertex + 2].texCoord.v = data->corner[0].v;
            vertices[vertex + 3].position.x = element->corners[0].x + cursor + characterWidth;
            vertices[vertex + 3].position.y = element->corners[3].y * scale;
            vertices[vertex + 3].color = entry->channels.named.colors[3];
            vertices[vertex + 3].texCoord.u = data->corner[1].u;
            vertices[vertex + 3].texCoord.v = data->corner[1].v;
            cursor += spacing +
                      (vertices[quadCount * 4 + 2].position.x - vertices[quadCount * 4].position.x);
            quadCount++;
            vertex += 4;
        }
    }
    entry->quadCount = quadCount;

    /* Move the line to start at the element's left edge scaled by text width / element width. */
    f32 textWidth = vertices[(quadCount - 1) * 4 + 2].position.x - vertices[0].position.x;
    f32 offset =
        element->corners[0].x * (textWidth / (element->corners[2].x - element->corners[0].x)) -
        vertices[0].position.x;
    int quad;
    int first = 0; /* the quad's first vertex */
    for (quad = 0; quad < quadCount; quad++) {
        for (int k = 0; k < 4; k++) {
            vertices[first + k].position.x += offset;
            ToScreenB(&vertices[first + k].position.x, &vertices[first + k].position.y);
            entry->drawVertices[first + k].texCoord.u = vertices[first + k].texCoord.u;
            entry->drawVertices[first + k].texCoord.v = vertices[first + k].texCoord.v;
            entry->drawVertices[first + k].color = 0xFFFFFFFF;
        }
        first += 4;
    }

    entry->textWidth = textWidth;
    entry->field_0x140 = 0;
    entry->flags &= ~ENTRY_TRANSFORM_SET;
    entry->flags &= ~ENTRY_TINT_CHANNEL;
    entry->flags &= ~ENTRY_ALL_CHANNELS_SET;
    entry->flags &= ~ENTRY_COLOR_CHANNELS;
    entry->channels.named.tint = -1;
}

static void BuildEntries(MotionPaletteLayer *layer, int index, const LayerData *src,
                         MotionPaletteEntry *parent, const SceneData *scene,
                         const FontList *fonts) {
    MotionPaletteEntry *entry = &layer->entries[index];
    ElementData *element = src->elements[index];

    BuildEntry(entry, element, scene, fonts);
    if (!(element->flags & ELEMENT_FLAG_0x400) || !(element->flags & ELEMENT_FLAG_0x800) ||
        !(element->flags & ELEMENT_FLAG_0x2)) {
        AllocEntryMatrices(entry);
    }
    if (src->links[index].child >= 0) {
        BuildEntries(layer, src->links[index].child, src, entry, scene, fonts);
    }
    if (parent != NULL && entry->matrix.sub0 != NULL) {
        AllocEntryMatrices(parent);
    }
    if (src->links[index].next >= 0) {
        BuildEntries(layer, src->links[index].next, src, parent, scene, fonts);
    }
}

static inline MatrixValue *TakePoolMatrix() {
    MatrixValue *matrix = s_pMatrixPool;
    s_pMatrixPool++;
    s_matrixPoolUsed++;
    return matrix;
}

void AllocEntryMatrices(MotionPaletteEntry *entry) {
    if (entry->matrix.sub1 == NULL || entry->matrix.sub0 == NULL) {
        entry->matrix.sub0 = TakePoolMatrix();
        entry->matrix.sub1 = TakePoolMatrix();
    }
}

void ReleasePalette(MotionPalette *palette) {
    for (int i = 0; i < palette->layerCount; i++) {
        for (int j = 0; j < palette->layers[i].entryCount; j++) {
            MotionPaletteEntry *entry = &palette->layers[i].entries[j];
            entry->matrix.sub1 = NULL;
            entry->matrix.sub0 = NULL;
            if (entry->overrides != NULL) {
                Free(entry->overrides);
                entry->overrides = NULL;
            }
            if (entry->ownsVertices && entry->vertices != NULL) {
                Free(entry->vertices);
                entry->vertices = NULL;
            }
        }
    }
    if (palette->matrixPool != NULL) {
        Free(palette->matrixPool);
        palette->matrixPool = NULL;
    }
}

void ReleaseEntry(MotionPaletteEntry *entry) {
    entry->matrix.sub1 = NULL;
    entry->matrix.sub0 = NULL;
    if (entry->overrides != NULL) {
        Free(entry->overrides);
        entry->overrides = NULL;
    }
    if (entry->ownsVertices && entry->vertices != NULL) {
        Free(entry->vertices);
        entry->vertices = NULL;
    }
}

/* Clears ENTRY_SUBTREE_SET of an entry and its ancestors and marks the root's layer
 * and palette for an update. */
void MarkEntryDirty(MotionPaletteEntry *entry) {
    entry->flags &= ~ENTRY_SUBTREE_SET;
    if (entry->parent != NULL) {
        MarkEntryDirty(entry->parent);
    } else {
        MotionPaletteLayer *layer = entry->layer;
        layer->field_0x8 = 0;
        layer->palette->field_0x8 = 0;
        layer->palette->field_0x30 = 1;
    }
}

static void MarkLayerMatrixUsers(MotionPaletteLayer *layer, const LayerData *src);

static inline void ClearEntryMatrices(MotionPalette *palette) {
    for (int i = 0; i < palette->layerCount; i++) {
        for (int j = 0; j < palette->layers[i].entryCount; j++) {
            palette->layers[i].entries[j].matrix.sub1 = NULL;
            palette->layers[i].entries[j].matrix.sub0 = NULL;
        }
    }
}

int CountPaletteMatrices(MotionPalette *palette, const SceneData *scene) {
    ClearEntryMatrices(palette);

    for (int i = 0; i < scene->layerCount; i++) {
        MarkLayerMatrixUsers(&palette->layers[i], &scene->layers[i]);
    }

    int matrixCount = 0;
    for (int i = 0; i < palette->layerCount; i++) {
        for (int j = 0; j < palette->layers[i].entryCount; j++) {
            if (palette->layers[i].entries[j].matrix.sub0 != NULL) {
                matrixCount += 2;
            }
        }
    }

    ClearEntryMatrices(palette);
    return matrixCount;
}

static void MarkMatrixUsers(MotionPaletteLayer *layer, int index, const LayerData *src,
                            MotionPaletteEntry *parent);

static void MarkLayerMatrixUsers(MotionPaletteLayer *layer, const LayerData *src) {
    if (src->rootIndex >= 0) {
        MarkMatrixUsers(layer, src->rootIndex, src, NULL);
    }
}

/* Marks the entries that need extra matrices, and their ancestors, with a non-null sub0 so that
 * CountPaletteMatrices can size the pool. */
static void MarkMatrixUsers(MotionPaletteLayer *layer, int index, const LayerData *src,
                            MotionPaletteEntry *parent) {
    MotionPaletteEntry *entry = &layer->entries[index];
    u32 flags = src->elements[index]->flags;

    if (!(flags & ELEMENT_FLAG_0x400) || !(flags & ELEMENT_FLAG_0x800) ||
        !(flags & ELEMENT_FLAG_0x2)) {
        entry->matrix.sub0 = reinterpret_cast<MatrixValue *>(1);
    }
    if (src->links[index].child >= 0) {
        MarkMatrixUsers(layer, src->links[index].child, src, entry);
    }
    if (parent != NULL && entry->matrix.sub0 != NULL) {
        parent->matrix.sub0 = reinterpret_cast<MatrixValue *>(1);
    }
    if (src->links[index].next >= 0) {
        MarkMatrixUsers(layer, src->links[index].next, src, parent);
    }
}

void SetMatrixPool(MatrixValue *pool, int count) {
    s_pMatrixPool = pool;
    s_matrixPoolSize = count;
    s_matrixPoolUsed = 0;
}

void ClearMatrixPool() {
    s_pMatrixPool = NULL;
}

} // namespace CSD
} // namespace Chao
