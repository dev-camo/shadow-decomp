/* DebugDispCapsule (class name from RTTI): see Game/DebugDispCapsule.h. File name inferred from
 * the class. Definitions are in reverse address order (the compiler emits functions last-defined
 * first). */
/* FrameRotationAxes.h is included for its axes alone (inferred from the .rodata bytes: nothing in
 * this file calls its functions). The unit's .rodata starts with the three axes (USA (GUPE8P)
 * 0x80505A00), and Render addresses its vector templates from the start of the section, so the
 * unreferenced axes are kept, as in the other files that include the header.
 * Not matching, in the data: between the axes and Render's four templates the original has 0x1C
 * zero bytes (0x80505A24) and the string "DebugDispCapsule" (0x80505A40), 0x30 bytes in all that
 * nothing in the executable references in any region. They are not reproduced: no kept code shows
 * what they belong to (HintRing and TVehicleCarMove have the same 0x1C zero bytes after their
 * axes, and DebugDisp.cpp keeps its own name string, "DebugDispDeleteList", as a task name). So
 * Render's twelve template loads (0x802E1E1C to 0x802E1E64) read offsets 0x30 lower than the
 * original's, with the same registers and templates; they are the only differing words of the
 * five functions the original object has (the destructor, Render, Draw, the constructor and the
 * weak DebugDispBase constructor), and this .rodata is 0x30 bytes shorter. The executable links
 * the original object, which keeps the weak base constructor; the base destructor and vtable come
 * from other objects. In the rest of the compiled object:
 * - .text is 0x3FC bytes against 0x3B4: it also has the weak DebugDispBase destructor (0x48 bytes);
 * - .data has the weak DebugDispBase vtable (0x10 bytes) at 0x1C, where the original has four
 *   zero bytes of padding;
 * - .sdata2 is 0x14 writable bytes against 8 read-only ones: two doubles (0.5 and 3.0) from the
 *   <cmath> that FrameRotationAxes.h includes, which nothing references, come first, so the 2.0f
 *   scale is at 0x10 instead of 0;
 * - .sbss2 is 4 bytes against 8.
 * Revisit when a kept reader of those bytes or the function that used the string is found. */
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
