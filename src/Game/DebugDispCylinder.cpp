/* DebugDispCylinder (class name from RTTI): see Game/DebugDispCylinder.h. File name inferred from
 * the class. Definitions are in reverse address order (the compiler emits functions last-defined
 * first). */
#include "Game/DebugDispCylinder.h"
#include "Game/ToRwMatrix.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/RpAtomicMCC.h"
#include <rw/rpworld.h>

namespace SonicteamUSA {
namespace System {

DebugDispCylinder::DebugDispCylinder(const Vector3 &center, const UnkRotation3 &rotation,
                                     const ColorARGB &color, RotateOrder order, float halfLength,
                                     float radius)
    : DebugDispBase(color), m_cylinder(center, rotation, ROTATE_ORDER_XYZ, halfLength, radius),
      m_order(order) {}

void DebugDispCylinder::Draw() {
    Render(fn_800169F8(&m_cylinder.m_center), m_cylinder.GetHalfLength(), m_cylinder.GetRadius(),
           m_cylinder.m_rotation, m_color, m_order);
}

void DebugDispCylinder::Render(const Vector3 &center, float halfLength, float radius,
                               const UnkRotation3 &rotation, const ColorARGB &color,
                               RotateOrder order) {
    Matrix34 matrix = Matrix34::Translation(center);
    RotateMatrix(&matrix, &rotation, order);
    float diameter = 2.0f * radius;
    matrix.Scale(diameter, diameter, 2.0f * halfLength);

    /* Declared const: without it the clump is loaded into another register and copied (as in
     * DebugDispBox). */
    RpClump *const clump = g_debugCylinderModel;
    RwFrame *frame = static_cast<RwFrame *>(clump->object.parent);
    frame->modelling = ToRwMatrix(matrix);
    RwFrameUpdateObjects(frame);

    RwRGBA rgba = ToRwRGBA(color);
    SetClumpRenderColor(clump, &rgba);
    RpClumpRender(clump);
}

} // namespace System
} // namespace SonicteamUSA
