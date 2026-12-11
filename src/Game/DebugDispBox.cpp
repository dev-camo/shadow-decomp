/* DebugDispBox (class name from RTTI): see Game/DebugDispBox.h. File name inferred from the class.
 * Definitions are in reverse address order (the compiler emits functions last-defined first). */
#include "Game/DebugDispBox.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_80037A80.h"
#include <rw/rpworld.h>

namespace SonicteamUSA {
namespace System {

DebugDispBox::DebugDispBox(const Fn8040Vector3 *center, const Fn8040Vector3 *halfSize,
                           const UnkRotation3 *rotation, const UnkDebugColor_802E0E84 &color,
                           int order)
    : DebugDispBase(color), m_box(center, halfSize, rotation, 0), m_order(order) {}

void DebugDispBox::Draw() {
    Render(fn_800169F8(&m_box.m_center), fn_800169F8(&m_box.m_halfSize), &m_box.m_rotation, m_color,
           m_order);
}

void DebugDispBox::Render(const Fn8040Vector3 &center, const Fn8040Vector3 &halfSize,
                          const UnkRotation3 *rotation, const UnkDebugColor_802E0E84 &color,
                          int order) {
    Fn8040Matrix34 matrix = fn_8040B034(center);
    fn_8001E070(&matrix, rotation, order);
    fn_8040B720(&matrix, 2.0f * halfSize.x, 2.0f * halfSize.y, 2.0f * halfSize.z);

    /* Declared const: without it the clump is loaded into another register and copied (one
     * instruction more than the original). */
    RpClump *const clump = lbl_805F06E0;
    RwFrame *frame = static_cast<RwFrame *>(clump->object.parent);
    frame->modelling = fn_800591F0(matrix);
    fn_8048722C(frame);

    RwRGBA rgba = ToRwRGBA(color);
    fn_80037B84(clump, &rgba);
    fn_80456BC4(clump);
}

} // namespace System
} // namespace SonicteamUSA
