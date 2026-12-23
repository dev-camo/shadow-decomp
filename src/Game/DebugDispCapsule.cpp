/* DebugDispCapsule (class name from RTTI): see Game/DebugDispCapsule.h. File name inferred from
 * the class. Definitions are in reverse address order (the compiler emits functions last-defined
 * first). */
/* FrameRotationAxes.h is included for its axes alone (inferred from the .rodata bytes: nothing in
 * this file calls its functions). The unit's .rodata starts with the three axes (USA (GUPE8P)
 * 0x80505A00), and Render addresses its vector templates from the start of the section, so the
 * unreferenced axes are kept, as in the other files that include the header. The zero templates of
 * ToRwV3d.h follow them (0x80505A24): UnkWorld_80021B08.h includes it through RangeBase.h.
 * Not matching, in the data: between those and Render's four templates the original has the string
 * "DebugDispCapsule" (0x80505A40), 0x14 bytes that nothing in the executable references in any
 * region. It is not reproduced: no kept code shows what it belongs to (DebugDisp.cpp keeps its own
 * name string, "DebugDispDeleteList", as a task name). So Render's twelve template loads
 * (0x802E1E1C to 0x802E1E64) read offsets 0x14 lower than the original's, with the same registers
 * and templates; they are the only differing words of the five functions the original object has
 * (the destructor, Render, Draw, the constructor and the weak DebugDispBase constructor), and this
 * .rodata is 0x14 bytes shorter. The executable links the original object, which keeps the weak
 * base constructor. The rest of the compiled object differs only in what the linker drops: weak
 * copies of inline functions and of DebugDispBase's vtable, and the two doubles of <cmath>'s sqrtf
 * at the start of .sdata2.
 * Revisit when the function that used the string is found. */
#include "Game/DebugDispCapsule.h"
#include "Game/FrameRotationAxes.h"
#include "Game/ToRwMatrix.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_80037A80.h"
#include <rw/rpworld.h>

namespace SonicteamUSA {
namespace System {

DebugDispCapsule::DebugDispCapsule(const Vector3 *center, const UnkRotation3 *rotation,
                                   const UnkDebugColor_802E0E84 &color, int order, float halfLength,
                                   float radius)
    : DebugDispBase(color), m_capsule(*center, *rotation, 0, halfLength, radius), m_order(order) {}

void DebugDispCapsule::Draw() {
    Render(fn_800169F8(&m_capsule.m_center), m_capsule.GetHalfLength(), m_capsule.GetRadius(),
           &m_capsule.m_rotation, m_color, m_order);
}

void DebugDispCapsule::Render(const Vector3 &center, float halfLength, float radius,
                              const UnkRotation3 *rotation, const UnkDebugColor_802E0E84 &color,
                              int order) {
    Matrix34 matrix = Matrix34::Translation(center);
    fn_8001E070(&matrix, rotation, order);

    /* Declared const: without it the clump is loaded into another register and copied (as in
     * DebugDispBox). */
    RpClump *const clump = lbl_805F06E8;
    RwFrame *frame = static_cast<RwFrame *>(clump->object.parent);
    frame->modelling = ToRwMatrix(matrix);
    RwFrameUpdateObjects(frame);

    RwRGBA rgba = ToRwRGBA(color);
    fn_80037B84(clump, &rgba);

    RwFrame *part = frame->child->child;
    float diameter = 2.0f * radius;
    RwV3d bodyScale = {diameter, diameter, 2.0f * halfLength};
    RwV3d capScale = {diameter, diameter, diameter};
    RwV3d negativeCapOffset = {0.0f, 0.0f, -halfLength};
    RwV3d positiveCapOffset = {0.0f, 0.0f, halfLength};

    RwFrameTranslate(part, &negativeCapOffset, rwCOMBINEREPLACE);
    RwFrameScale(part, &capScale, rwCOMBINEPRECONCAT);
    part = part->next;
    RwFrameTranslate(part, &positiveCapOffset, rwCOMBINEREPLACE);
    RwFrameScale(part, &capScale, rwCOMBINEPRECONCAT);
    RwFrameScale(part->next, &bodyScale, rwCOMBINEREPLACE);

    RpClumpRender(clump);
}

} // namespace System
} // namespace SonicteamUSA
