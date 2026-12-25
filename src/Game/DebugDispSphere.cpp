/* DebugDispSphere (class name from RTTI): see Game/DebugDispSphere.h. File name inferred from the
 * class. Definitions are in reverse address order (the compiler emits functions last-defined
 * first). */
#include "Game/DebugDispSphere.h"
#include "Game/ToRwMatrix.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/RpAtomicMCC.h"
#include <rw/rpworld.h>

namespace SonicteamUSA {
namespace System {

DebugDispSphere::DebugDispSphere(const Vector3 &center, const UnkDebugColor_802E0E84 &color,
                                 float radius)
    : DebugDispBase(color), m_sphere(center, radius) {}

void DebugDispSphere::Draw() {
    Render(fn_800169F8(&m_sphere.m_center), m_color, m_sphere.m_radius);
}

void DebugDispSphere::Render(const Vector3 &center, const UnkDebugColor_802E0E84 &color,
                             float radius) {
    Matrix34 matrix = Matrix34::Translation(center);
    /* Scaled by the diameter: the sphere model is one unit across (inferred). */
    radius *= 2.0f;
    matrix.Scale(radius, radius, radius);

    RpClump *const clump = lbl_805F06DC;
    RwFrame *frame = static_cast<RwFrame *>(clump->object.parent);
    frame->modelling = ToRwMatrix(matrix);
    RwFrameUpdateObjects(frame);

    RwRGBA rgba = ToRwRGBA(color);
    SetClumpRenderColor(clump, &rgba);
    RpClumpRender(clump);
}

} // namespace System
} // namespace SonicteamUSA
