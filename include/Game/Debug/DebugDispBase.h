#ifndef GAME_DEBUG_DEBUGDISPBASE_H
#define GAME_DEBUG_DEBUGDISPBASE_H

#include "Game/Math/ColorARGB.h"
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
    DebugDispBase(const ColorARGB &color) : m_color(color) {}
    virtual ~DebugDispBase() {}
    /* Draws the shape with its model clump (name inferred). */
    virtual void Draw() = 0;

    /* 0x4 */ ColorARGB m_color;
};
CHECK_SIZEOF(DebugDispBase, 0x8);

} // namespace System
} // namespace SonicteamUSA

/* The models that the shapes draw (names inferred from the file names in DebugDisp::LoadModels).
 * The cube is for DebugDispBox, and DebugDispLine draws the cylinder too. The shapes do not check
 * them for null. */
extern RpClump *g_debugSphereModel;
extern RpClump *g_debugCubeModel;
extern RpClump *g_debugCylinderModel;
extern RpClump *g_debugCapsuleModel;

/* The colour as an RwRGBA (name inferred).
 * Matching workaround: an inline function that returns an aggregate built with an initializer list,
 * as ToRwV3d is (ToRwV3d.h). The shapes build the colour in a zero template (.sbss2), store
 * the bytes and copy the result into the object they pass on. Revisit when the original conversion
 * is identified. */
static inline RwRGBA ToRwRGBA(const ColorARGB &color) {
    RwRGBA result = {color.red, color.green, color.blue, color.alpha};
    return result;
}

#endif
