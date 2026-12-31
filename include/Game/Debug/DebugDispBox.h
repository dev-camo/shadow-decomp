#ifndef GAME_DEBUG_DEBUGDISPBOX_H
#define GAME_DEBUG_DEBUGDISPBOX_H

#include "Game/Debug/DebugDispBase.h"
#include "Game/Collision/RangeBoxShape.h"
#include "Game/Math/RotateOrder.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {

/* DebugDispBox (class name from RTTI): a debug box, created by DrawDebugBox. */
class DebugDispBox : public DebugDispBase {
  public:
    DebugDispBox(const Vector3 &center, const Vector3 &halfSize, const Angle3 &rotation,
                 const ColorARGB &color, RotateOrder order);
    virtual void Draw();

  private:
    /* Draws the box model at center, turned by rotation in the given order and scaled to twice
     * halfSize, in color (name inferred). The cube model must be loaded and have a live, writable
     * parent frame: Render writes the matrix into that frame without checking either. */
    void Render(const Vector3 &center, const Vector3 &halfSize, const Angle3 &rotation,
                const ColorARGB &color, RotateOrder order);

    /* 0x08 */ Range::RangeBoxShape m_box;
    /* 0x30 */ RotateOrder m_order;
};
CHECK_SIZEOF(DebugDispBox, 0x34);

} // namespace System
} // namespace SonicteamUSA

#endif
