/* DebugDispCapsule (class name from RTTI): see DebugDispCapsule.h. File name inferred from
 * the class. Definitions are in reverse address order (the compiler emits functions last-defined
 * first). */
/* Matching workaround: FrameRotationAxes.h is included for its axes alone (inferred from the
 * .rodata bytes: nothing in this file calls its functions). Revisit when the header from which the
 * original has them is found. The unit's .rodata starts with the three axes (USA (GUPE8P)
 * 0x80505A00), and Render addresses its vector templates from the start of the section, so the
 * unreferenced axes are kept, as in the other files that include the header. The zero templates of
 * ToRwV3d.h, which DebugDispCapsule.h includes, follow them (0x80505A24). */
#include "Game/Math/FrameRotationAxes.h"
#include "Game/Debug/DebugDispCapsule.h"
#include "Game/Math/ToRwMatrix.h"
#include "Game/Math/ToRwV3d.h"
#include "Game/System/RpAtomicMCC.h"
#include <rw/rpworld.h>

/* The shape's name (the original string, USA (GUPE8P) 0x80505A40). Nothing reads it in any region;
 * it is still in the executable because the linker keeps this file's whole .rodata. The North
 * American Xbox release has the pointer to it as well (0x4E6A48, a writable variable that nothing
 * reads either) and one like it for each of the eight other debug shapes, from DebugDispBox
 * (0x4E69E4) to DebugDispSphereMatrix (0x4E6B30). The variable's name is inferred. */
static const char *s_name = "DebugDispCapsule";

namespace SonicteamUSA {
namespace System {

DebugDispCapsule::DebugDispCapsule(const Vector3 &center, float halfLength, float radius,
                                   const Angle3 &rotation, const ColorARGB &color,
                                   RotateOrder order)
    : DebugDispBase(color), m_capsule(center, rotation, ROTATE_ORDER_XYZ, halfLength, radius),
      m_order(order) {}

void DebugDispCapsule::Draw() {
    Render(ToVector3(&m_capsule.m_center), m_capsule.m_halfLength, m_capsule.m_radius,
           m_capsule.m_rotation, m_color, m_order);
}

void DebugDispCapsule::Render(const Vector3 &center, float halfLength, float radius,
                              const Angle3 &rotation, const ColorARGB &color, RotateOrder order) {
    Matrix34 matrix = Matrix34::Translation(center);
    RotateMatrix(&matrix, &rotation, order);

    /* Declared const: without it the clump is loaded into another register and copied (as in
     * DebugDispBox). */
    RpClump *const clump = g_debugCapsuleModel;
    RwFrame *frame = static_cast<RwFrame *>(clump->object.parent);
    frame->modelling = ToRwMatrix(matrix);
    RwFrameUpdateObjects(frame);

    RwRGBA rgba = ToRwRGBA(color);
    SetClumpRenderColor(clump, &rgba);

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
