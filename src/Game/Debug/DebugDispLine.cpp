/* DebugDispLine (class name from RTTI): see DebugDispLine.h. File name inferred from the
 * class. Definitions are in reverse address order (the compiler emits functions last-defined
 * first). */
#include "Game/Debug/DebugDispLine.h"
#include "Game/Math/FrameRotationAxes.h"
#include "Game/Math/ToRwV3d.h"
#include "Game/System/RpAtomicMCC.h"
#include "Game/System/DrawUtility.h"
#include <rw/rpworld.h>

using Sonicteam::System::Geometry::Line;

namespace SonicteamUSA {
namespace System {

DebugDispLine::DebugDispLine(const Line &segment, float width, const ColorARGB &color)
    : DebugDispBase(color), m_segment(segment), m_width(width) {}

void DebugDispLine::Draw() {
    Render(m_segment, m_width, m_color);
}

void DebugDispLine::Render(const Line &segment, float width, const ColorARGB &color) {
    if (width == 0.0f) {
        DrawLine(segment, color);
    } else {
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
        GetAngleXY(direction, &pitch, &yaw);
        RotateY(frame, rwCOMBINEPRECONCAT, yaw);
        RotateX(frame, rwCOMBINEPRECONCAT, pitch);
        RwFrameScale(frame, &scale, rwCOMBINEPRECONCAT);

        RwRGBA rgba = ToRwRGBA(color);
        SetClumpRenderColor(clump, &rgba);
        RpClumpRender(clump);
    }
}

} // namespace System
} // namespace SonicteamUSA
