/* DebugDispBox (class name from RTTI): see Game/DebugDispBox.h. File name inferred from the class.
 * Definitions are in reverse address order (the compiler emits functions last-defined first). */
#include "Game/DebugDispBox.h"
#include "Game/ToRwMatrix.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/RpAtomicMCC.h"
#include <rw/rpworld.h>

namespace SonicteamUSA {
namespace System {

DebugDispBox::DebugDispBox(const Vector3 *center, const Vector3 *halfSize,
                           const UnkRotation3 *rotation, const UnkDebugColor_802E0E84 &color,
                           int order)
    : DebugDispBase(color), m_box(*center, *halfSize, *rotation, 0), m_order(order) {}

void DebugDispBox::Draw() {
    Render(fn_800169F8(&m_box.m_center), fn_800169F8(&m_box.m_halfSize), &m_box.m_rotation, m_color,
           m_order);
}

void DebugDispBox::Render(const Vector3 &center, const Vector3 &halfSize,
                          const UnkRotation3 *rotation, const UnkDebugColor_802E0E84 &color,
                          int order) {
    Matrix34 matrix = Matrix34::Translation(center);
    fn_8001E070(&matrix, rotation, order);
    matrix.Scale(2.0f * halfSize.x, 2.0f * halfSize.y, 2.0f * halfSize.z);

    /* Declared const: without it the clump is loaded into another register and copied (one
     * instruction more than the original). */
    RpClump *const clump = lbl_805F06E0;
    RwFrame *frame = static_cast<RwFrame *>(clump->object.parent);
    frame->modelling = ToRwMatrix(matrix);
    RwFrameUpdateObjects(frame);

    RwRGBA rgba = ToRwRGBA(color);
    SetClumpRenderColor(clump, &rgba);
    RpClumpRender(clump);
}

} // namespace System
} // namespace SonicteamUSA
