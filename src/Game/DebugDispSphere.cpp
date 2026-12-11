/* DebugDispSphere (class name from RTTI): see Game/DebugDispSphere.h. File name inferred from the
 * class. Definitions are in reverse address order (the compiler emits functions last-defined
 * first). */
#include "Game/DebugDispSphere.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_80037A80.h"
#include <rw/rpworld.h>

namespace SonicteamUSA {
namespace System {

DebugDispSphere::DebugDispSphere(const Fn8040Vector3 &center, const UnkDebugColor_802E0E84 &color,
                                 float radius)
    : DebugDispBase(color), m_sphere(center, radius) {}

void DebugDispSphere::Draw() {
    Render(fn_800169F8(&m_sphere.m_center), m_color, m_sphere.m_radius);
}

void DebugDispSphere::Render(const Fn8040Vector3 &center, const UnkDebugColor_802E0E84 &color,
                             float radius) {
    Fn8040Matrix34 matrix = fn_8040B034(center);
    /* Scaled by the diameter: the sphere model is one unit across (inferred). */
    radius *= 2.0f;
    fn_8040B720(&matrix, radius, radius, radius);

    RpClump *const clump = lbl_805F06DC;
    RwFrame *frame = static_cast<RwFrame *>(clump->object.parent);
    frame->modelling = fn_800591F0(matrix);
    fn_8048722C(frame);

    RwRGBA rgba = ToRwRGBA(color);
    fn_80037B84(clump, &rgba);
    fn_80456BC4(clump);
}

} // namespace System
} // namespace SonicteamUSA
