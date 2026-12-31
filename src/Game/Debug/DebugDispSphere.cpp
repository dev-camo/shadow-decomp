/* DebugDispSphere (class name from RTTI): see DebugDispSphere.h. File name inferred from the
 * class. Definitions are in reverse address order (the compiler emits functions last-defined
 * first). */
#include "Game/Debug/DebugDispSphere.h"
#include "Game/Math/ToRwMatrix.h"
#include "Game/Math/ToRwV3d.h"
#include "Game/System/RpAtomicMCC.h"
#include <rw/rpworld.h>

namespace SonicteamUSA {
namespace System {

DebugDispSphere::DebugDispSphere(const Vector3 &center, float radius, const ColorARGB &color)
    : DebugDispBase(color), m_sphere(center, radius) {}

void DebugDispSphere::Draw() {
    Render(ToVector3(&m_sphere.m_center), m_sphere.m_radius, m_color);
}

void DebugDispSphere::Render(const Vector3 &center, float radius, const ColorARGB &color) {
    Matrix34 matrix = Matrix34::Translation(center);
    /* Scaled by the diameter: the sphere model is one unit across (inferred). */
    radius *= 2.0f;
    matrix.Scale(radius, radius, radius);

    RpClump *const clump = g_debugSphereModel;
    RwFrame *frame = static_cast<RwFrame *>(clump->object.parent);
    frame->modelling = ToRwMatrix(matrix);
    RwFrameUpdateObjects(frame);

    RwRGBA rgba = ToRwRGBA(color);
    SetClumpRenderColor(clump, &rgba);
    RpClumpRender(clump);
}

} // namespace System
} // namespace SonicteamUSA
