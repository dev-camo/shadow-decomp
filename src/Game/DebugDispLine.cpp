/* DebugDispLine (class name from RTTI): see Game/DebugDispLine.h. File name inferred from the
 * class. Definitions are in reverse address order (the compiler emits functions last-defined
 * first). */
#include "Game/DebugDispLine.h"
#include "Game/FrameRotationAxes.h"
#include "Game/ToRwV3d.h"
#include "Game/RpAtomicMCC.h"
#include "Game/DrawUtility.h"
#include <rw/rpworld.h>

using Sonicteam::System::Geometry::Line;

namespace SonicteamUSA {
namespace System {

DebugDispLine::DebugDispLine(const Line &segment, const ColorARGB &color, float width)
    : DebugDispBase(color), m_segment(segment), m_width(width) {}

void DebugDispLine::Draw() {
    Render(m_segment, m_color, m_width);
}

void DebugDispLine::Render(const Line &segment, const ColorARGB &color, float width) {
    if (width == 0.0f) {
        DrawLine(segment, color);
        return;
    }

    RpClump *const clump = g_debugCylinderModel;
    RwFrame *frame = static_cast<RwFrame *>(clump->object.parent);

    Vector3 direction = segment.end - segment.start;
    RwV3d scale;
    scale.x = scale.y = width;
    scale.z = Distance(segment.start, segment.end);
    Vector3 midpoint = (segment.start + segment.end) * 0.5f;

    RwV3d position = ToRwV3d(midpoint);
    RwFrameTranslate(frame, &position, rwCOMBINEREPLACE);
    float pitch;
    float yaw;
    fn_8003B9E8(direction, &pitch, &yaw);
    fn_800E9CEC(frame, rwCOMBINEPRECONCAT, yaw);
    fn_800E9C64(frame, rwCOMBINEPRECONCAT, pitch);
    RwFrameScale(frame, &scale, rwCOMBINEPRECONCAT);

    RwRGBA rgba = ToRwRGBA(color);
    SetClumpRenderColor(clump, &rgba);
    RpClumpRender(clump);
}

} // namespace System
} // namespace SonicteamUSA
