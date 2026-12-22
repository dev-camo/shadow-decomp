#ifndef GAME_CSD_DRAW_H
#define GAME_CSD_DRAW_H

#include "Game/CSD/CTexList.h"
#include "Game/CSD/Matrix.h"
#include "Game/CSD/MotionPalette.h"

/* The functions of fn_8035E564.cpp, which draws a scene. Names are inferred from that code. */
namespace Chao {
namespace CSD {

/* Draws a scene's elements through the render state, layer by layer, element by element. The
 * texture list supplies the textures of the elements. The font-list argument is passed along to
 * DrawTextElement, which ignores it (type inferred from the scene caller). Names are inferred. */
void DrawScene(const Scene *scene, const RCPtr<CTexList> &texList, const FontCollection *fonts,
               const MotionPalette *palette);
void DrawLayer(const Scene *scene, const LayerData *layer, const RCPtr<CTexList> &texList,
               const FontCollection *fonts, const MotionPaletteLayer *paletteLayer);
/* Draws an element of type 1 (a quad) or 2 (text) when the element's field_0x8 and the entry's
 * field_0x140 are nonzero and the entry's field_0x20 is zero. */
void DrawElement(const Scene *scene, const Node *element, const RCPtr<CTexList> &texList,
                 const FontCollection *fonts, MotionPattern *entry);
void DrawQuadElement(const Scene *scene, const Node *element, const RCPtr<CTexList> &texList,
                     const MotionPattern *entry);
void DrawTextElement(const Scene *scene, const Node *element, const RCPtr<CTexList> &texList,
                     const FontCollection *fonts, const MotionPattern *entry);

/* Stores the point transformed by the matrix in *out, which may be the point itself. */
void TransformPoint(Vector2 *out, const Matrix *matrix, const Vector2 *point);

} // namespace CSD
} // namespace Chao

#endif
