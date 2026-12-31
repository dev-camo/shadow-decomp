#ifndef GAME_DEBUG_DEBUGDISPCYLINDER_H
#define GAME_DEBUG_DEBUGDISPCYLINDER_H

#include "Game/Debug/DebugDispBase.h"
#include "Game/Collision/RangeCylinderShape.h"
#include "Game/Math/RotateOrder.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {

/* DebugDispCylinder (class name from RTTI): a debug cylinder, created by DrawDebugCylinder. */
class DebugDispCylinder : public DebugDispBase {
  public:
    DebugDispCylinder(const Vector3 &center, float halfLength, float radius, const Angle3 &rotation,
                      const ColorARGB &color, RotateOrder order);
    virtual void Draw();

  private:
    /* Draws the cylinder model at center, turned by rotation in the given order and scaled to twice
     * radius across x and y and twice halfLength along z, in color (name inferred). The model must
     * be loaded and have a live, writable parent frame: Render writes the matrix into that frame
     * without checking either. */
    void Render(const Vector3 &center, float halfLength, float radius, const Angle3 &rotation,
                const ColorARGB &color, RotateOrder order);

    /* 0x08 */ Range::RangeCylinderShape m_cylinder;
    /* 0x2C */ RotateOrder m_order;
};
CHECK_SIZEOF(DebugDispCylinder, 0x30);

} // namespace System
} // namespace SonicteamUSA

#endif
