/* Draws a scene through the render state (Draw.h). The original file name is unknown; function and
 * helper names are inferred. Definitions are in reverse address order (deferred inlining emits the
 * last definition first). */
#include "Game/CSD/Draw.h"
#include "Game/CSD/CPlatform.h"
#include "Game/CSD/Matrix.h"
#include "Game/CSD/RenderState.h"

namespace Chao {
namespace CSD {

/* Passes the settings of an element and its entry to the render state. The Xbox version of the game
 * has this function out of line. */
static inline void SetElementState(const Node *element, const MotionPattern *entry) {
    GetRenderState().SetField0x30(entry->channels.named.field_0x30);
    if (entry->textures != NULL) {
        GetRenderState().SetFilter(GetFilter(element));
        GetRenderState().SetAddressing(GetAddressU(element), GetAddressV(element));
    }

    switch (GetBlendMode(element)) {
    case NODE_BLEND_NORMAL:
        GetRenderState().SetBlendMode(BLEND_MODE_ALPHA);
        break;
    case NODE_BLEND_ADD:
        GetRenderState().SetBlendMode(BLEND_MODE_ADD);
        break;
    }

    /* Cases 1 and 3 are separate: merging them leaves one case block fewer than the original. */
    int value;
    switch (GetVertexAlphaMode(element)) {
    case 0:
    case 2:
        value = 1;
        break;
    case 1:
        value = 0;
        break;
    case 3:
        value = 0;
        break;
    default:
        value = 1;
        break;
    }
    GetRenderState().SetVertexAlpha(value);
}

void DrawScene(const Scene *scene, const RCPtr<CTexList> &texList, const FontCollection *fonts,
               const MotionPalette *palette) {
    GetRenderState().Enter();
    for (int i = 0; i < scene->layerCount; i++) {
        DrawLayer(scene, &scene->layers[i], texList, fonts, &palette->layers[i]);
    }
    GetRenderState().Leave();
}

void DrawLayer(const Scene *scene, const LayerData *layer, const RCPtr<CTexList> &texList,
               const FontCollection *fonts, const MotionPaletteLayer *paletteLayer) {
    for (int i = 0; i < layer->elementCount; i++) {
        DrawElement(scene, layer->elements[i], texList, fonts, &paletteLayer->entries[i]);
    }
}

void DrawElement(const Scene *scene, const Node *element, const RCPtr<CTexList> &texList,
                 const FontCollection *fonts, MotionPattern *entry) {
    if (element->enabled != 0 && entry->combinedHidden == 0 && entry->updated != 0) {
        switch (element->type) {
        case NODE_TYPE_NULL:
            /* Not drawn. */
            return;
        case NODE_TYPE_QUAD:
            DrawQuadElement(scene, element, texList, entry);
            break;
        case NODE_TYPE_TEXT:
            DrawTextElement(scene, element, texList, fonts, entry);
            break;
        }
    }
}

void TransformPoint(Vector2 *out, const Matrix *matrix, const Vector2 *point) {
    f32 x = point->x;
    f32 y = point->y;
    f32 transformedX = matrix->m[2] + (matrix->m[0] * x + matrix->m[1] * y);
    f32 transformedY = matrix->m[5] + (matrix->m[3] * x + matrix->m[4] * y);

    out->x = transformedX;
    out->y = transformedY;
}

void DrawQuadElement(const Scene *scene, const Node *element, const RCPtr<CTexList> &texList,
                     const MotionPattern *entry) {
    const std::int32_t *values = entry->channels.named.field_0x30;

    if (entry->textures != NULL) {
        GetRenderState().SetTexture(texList, entry->textures[0]);
    }
    SetElementState(element, entry);
    if (entry->textures != NULL) {
        GetRenderState().SetTextured(1);
        GetRenderState().Apply();
        GetPlatform()->DrawPrimitive2D(entry->drawVertices, 4, values, 3);
    } else {
        GetRenderState().SetTextured(0);
        GetRenderState().Apply();
        GetPlatform()->DrawPlainPrimitive2D(
            reinterpret_cast<const PlainVertex *>(entry->drawVertices), 4, values, 3);
    }
}

void DrawTextElement(const Scene *scene, const Node *element, const RCPtr<CTexList> &texList,
                     const FontCollection *fonts, const MotionPattern *entry) {
    if (entry->textures == NULL) {
        return;
    }
    const std::int32_t *values = entry->channels.named.field_0x30;

    SetElementState(element, entry);

    int vertex = 0;
    for (int quad = 0; quad < entry->quadCount; quad++) {
        if (entry->textures[quad] >= 0) {
            GetRenderState().SetTextured(1);
            GetRenderState().SetTexture(texList, entry->textures[quad]);
            GetRenderState().Apply();
            GetPlatform()->DrawPrimitive2D(&entry->drawVertices[vertex], 4, values, 3);
        } else {
            /* Glyphs without a texture are drawn as plain quads. The corners are copied one by
             * one: a loop over them compiles to a counted loop, where the original has
             * straight-line code. */
            PlainVertex plain[4];

            plain[0].position = entry->drawVertices[vertex].position;
            plain[0].color = entry->drawVertices[vertex].color;
            plain[1].position = entry->drawVertices[vertex + 1].position;
            plain[1].color = entry->drawVertices[vertex + 1].color;
            plain[2].position = entry->drawVertices[vertex + 2].position;
            plain[2].color = entry->drawVertices[vertex + 2].color;
            plain[3].position = entry->drawVertices[vertex + 3].position;
            plain[3].color = entry->drawVertices[vertex + 3].color;
            GetRenderState().SetTextured(0);
            GetRenderState().Apply();
            GetPlatform()->DrawPlainPrimitive2D(plain, 4, values, 3);
        }
        vertex += 4;
    }
}

} // namespace CSD
} // namespace Chao
