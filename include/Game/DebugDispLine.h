#ifndef GAME_DEBUGDISPLINE_H
#define GAME_DEBUGDISPLINE_H

#include "Game/DebugDispBase.h"
#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {

/* DebugDispLine (class name from RTTI): a debug line that fn_802E0AA0 creates and queues. */
class DebugDispLine : public DebugDispBase {
  public:
    DebugDispLine(const Sonicteam::System::Geometry::Line &segment,
                  const UnkDebugColor_802E0E84 &color, float width);
    virtual void Draw();

  private:
    /* Draws the segment in color (name inferred). With a width of 0 it draws a thin line with
     * fn_80039920. Otherwise it draws the line model: the clump lbl_805F06E4's frame is moved to
     * the segment's midpoint, turned about y by the yaw and about x by the pitch of the direction
     * from start to end (fn_8003B9E8), and scaled to width across x and y and to the segment's
     * length along z (width name inferred from that scale). The clump must then be loaded with a
     * live, writable parent frame: Render writes to it without checking either. */
    void Render(const Sonicteam::System::Geometry::Line &segment,
                const UnkDebugColor_802E0E84 &color, float width);

    /* 0x08 */ Sonicteam::System::Geometry::Line m_segment;
    /* 0x20 */ float m_width;
};
CHECK_SIZEOF(DebugDispLine, 0x24);

} // namespace System
} // namespace SonicteamUSA

#endif
