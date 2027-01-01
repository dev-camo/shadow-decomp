#ifndef GAME_DEBUG_DEBUGDISPLINE_H
#define GAME_DEBUG_DEBUGDISPLINE_H

#include "Game/Debug/DebugDispBase.h"
#include "Game/Math/Geometry.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {

/* DebugDispLine (class name from RTTI): a debug line, created by DrawDebugLine. */
class DebugDispLine : public DebugDispBase {
  public:
    DebugDispLine(const Sonicteam::System::Geometry::Line &segment, float width,
                  const ColorARGB &color);
    virtual void Draw();

  private:
    /* Draws the segment in color (name inferred). With a width of 0 it draws a thin line with
     * DrawLine. Otherwise it draws the cylinder model: its frame is moved to the segment's
     * midpoint, turned about y by the yaw and about x by the pitch of the direction from start to
     * end (GetAngleXY), and scaled to width across x and y and to the segment's length along z
     * (width name inferred from that scale). The model must then be loaded with a live, writable
     * parent frame: Render writes to it without checking either. */
    void Render(const Sonicteam::System::Geometry::Line &segment, float width,
                const ColorARGB &color);

    /* 0x08 */ Sonicteam::System::Geometry::Line m_segment;
    /* 0x20 */ float m_width;
};
CHECK_SIZEOF_GC(DebugDispLine, 0x24);
CHECK_SIZEOF_PS2(DebugDispLine, 0x40);

} // namespace System
} // namespace SonicteamUSA

#endif
