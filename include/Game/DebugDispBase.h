#ifndef GAME_DEBUGDISPBASE_H
#define GAME_DEBUGDISPBASE_H

#include "Game/DebugDisp.h"
#include <rw/rwcore.h>
#include "layout_check.h"

struct RpClump;

namespace SonicteamUSA {
namespace System {

/* DebugDispBase (class name from RTTI): the base of the debug shapes (DebugDispBox and the other
 * DebugDisp classes), which keeps the shape's colour. Its vtable (USA (GUPE8P) 0x8055928C) holds
 * the destructor and a null Draw slot, so Draw is pure virtual. */
class DebugDispBase {
  public:
    DebugDispBase(const UnkDebugColor_802E0E84 &color) : m_color(color) {}
    virtual ~DebugDispBase() {}
    /* Draws the shape with its model clump (name inferred). */
    virtual void Draw() = 0;

    /* 0x4 */ UnkDebugColor_802E0E84 m_color;
};
CHECK_SIZEOF(DebugDispBase, 0x8);

} // namespace System
} // namespace SonicteamUSA

/* The model clumps that the shapes draw (placeholder names; set elsewhere, and the shapes do not
 * check them for null): lbl_805F06DC for DebugDispSphere, lbl_805F06E0 for DebugDispBox and
 * lbl_805F06E4 for DebugDispCylinder (which DebugDispLine draws too) and lbl_805F06E8 for
 * DebugDispCapsule. */
extern RpClump *lbl_805F06DC;
extern RpClump *lbl_805F06E0;
extern RpClump *lbl_805F06E4;
extern RpClump *lbl_805F06E8;

/* The colour as an RwRGBA: the first byte is the alpha, the other three red, green and blue (name
 * inferred; the shapes store the first byte last, in the alpha of the RwRGBA they pass to
 * SetClumpRenderColor).
 * Matching workaround: an inline function that returns an aggregate built with an initializer
 * list, as ToRwV3d is (Game/ToRwV3d.h). The shapes build the colour in a zero template (.sbss2),
 * store the bytes and copy the result into the object they pass on. Revisit when the original
 * conversion is identified. */
static inline RwRGBA ToRwRGBA(const UnkDebugColor_802E0E84 &color) {
    RwRGBA result = {color.field_0x1, color.field_0x2, color.field_0x3, color.field_0x0};
    return result;
}

#endif
