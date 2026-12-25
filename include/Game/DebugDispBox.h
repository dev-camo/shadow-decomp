#ifndef GAME_DEBUGDISPBOX_H
#define GAME_DEBUGDISPBOX_H

#include "Game/DebugDispBase.h"
#include "Game/UnkBox_8002DBC8.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {

/* DebugDispBox (class name from RTTI): a debug box, created by DrawDebugBox. */
class DebugDispBox : public DebugDispBase {
  public:
    DebugDispBox(const Vector3 &center, const Vector3 &halfSize, const UnkRotation3 &rotation,
                 const ColorARGB &color, int order);
    virtual void Draw();

  private:
    /* Draws the box model at center, turned by rotation in the given rotation order (see
     * fn_8001E070) and scaled to twice halfSize, in color (name inferred). The cube model must be
     * loaded and have a live, writable parent frame: Render writes the matrix into that frame
     * without checking either. */
    void Render(const Vector3 &center, const Vector3 &halfSize, const UnkRotation3 &rotation,
                const ColorARGB &color, int order);

    /* 0x08 */ UnkBox_8002DBC8 m_box;
    /* The rotation order passed to fn_8001E070. */
    /* 0x30 */ int m_order;
};
CHECK_SIZEOF(DebugDispBox, 0x34);

} // namespace System
} // namespace SonicteamUSA

#endif
