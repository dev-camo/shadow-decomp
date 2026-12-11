/* DebugDispLine (class name from RTTI): see Game/DebugDispLine.h. File name inferred from the
 * class. Definitions are in reverse address order (the compiler emits functions last-defined
 * first). */
#include "Game/DebugDispLine.h"
#include "Game/FrameRotationAxes.h"
#include "Game/ToRwV3d.h"
#include "Game/fn_80037A80.h"
#include "Game/fn_80039920.h"
#include <rw/rpworld.h>

namespace SonicteamUSA {
namespace System {

DebugDispLine::DebugDispLine(const UnkSegment_80020A20 &segment,
                             const UnkDebugColor_802E0E84 &color, float width)
    : DebugDispBase(color), m_segment(segment), m_width(width) {}

void DebugDispLine::Draw() {
    Render(m_segment, m_color, m_width);
}

void DebugDispLine::Render(const UnkSegment_80020A20 &segment, const UnkDebugColor_802E0E84 &color,
                           float width) {
    if (width == 0.0f) {
        fn_80039920(segment, color);
        return;
    }

    RpClump *const clump = lbl_805F06E4;
    RwFrame *frame = static_cast<RwFrame *>(clump->object.parent);

    Fn8040Vector3 direction = segment.end - segment.start;
    RwV3d scale;
    scale.x = scale.y = width;
    scale.z = fn_8040D1B4(&segment.start, &segment.end);
    Fn8040Vector3 midpoint = (segment.start + segment.end) * 0.5f;

    RwV3d position = ToRwV3d(midpoint);
    fn_804875B0(frame, &position, rwCOMBINEREPLACE);
    float pitch;
    float yaw;
    fn_8003B9E8(&direction, &pitch, &yaw);
    fn_800E9CEC(frame, rwCOMBINEPRECONCAT, yaw);
    fn_800E9C64(frame, rwCOMBINEPRECONCAT, pitch);
    fn_8048764C(frame, &scale, rwCOMBINEPRECONCAT);

    RwRGBA rgba = ToRwRGBA(color);
    fn_80037B84(clump, &rgba);
    fn_80456BC4(clump);
}

} // namespace System
} // namespace SonicteamUSA
