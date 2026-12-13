/* DebugDispCylinder (class name from RTTI): see Game/DebugDispCylinder.h. File name inferred from
 * the class. Definitions are in reverse address order (the compiler emits functions last-defined
 * first). */
#include "Game/DebugDispCylinder.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_80037A80.h"
#include <rw/rpworld.h>

namespace SonicteamUSA {
namespace System {

DebugDispCylinder::DebugDispCylinder(const Fn8040Vector3 *center, const UnkRotation3 *rotation,
                                     const UnkDebugColor_802E0E84 &color, int order,
                                     float halfLength, float radius)
    : DebugDispBase(color), m_cylinder(center, rotation, 0, halfLength, radius), m_order(order) {}

void DebugDispCylinder::Draw() {
    Render(fn_800169F8(&m_cylinder.m_center), m_cylinder.GetHalfLength(), m_cylinder.GetRadius(),
           &m_cylinder.m_rotation, m_color, m_order);
}

void DebugDispCylinder::Render(const Fn8040Vector3 &center, float halfLength, float radius,
                               const UnkRotation3 *rotation, const UnkDebugColor_802E0E84 &color,
                               int order) {
    Fn8040Matrix34 matrix = fn_8040B034(center);
    fn_8001E070(&matrix, rotation, order);
    float diameter = 2.0f * radius;
    fn_8040B720(&matrix, diameter, diameter, 2.0f * halfLength);

    /* Declared const: without it the clump is loaded into another register and copied (as in
     * DebugDispBox). */
    RpClump *const clump = lbl_805F06E4;
    RwFrame *frame = static_cast<RwFrame *>(clump->object.parent);
    frame->modelling = fn_800591F0(matrix);
    fn_8048722C(frame);

    RwRGBA rgba = ToRwRGBA(color);
    fn_80037B84(clump, &rgba);
    fn_80456BC4(clump);
}

} // namespace System
} // namespace SonicteamUSA
