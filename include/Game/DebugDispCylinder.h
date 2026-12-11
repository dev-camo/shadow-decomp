#ifndef GAME_DEBUGDISPCYLINDER_H
#define GAME_DEBUGDISPCYLINDER_H

#include "Game/DebugDispBase.h"
#include "Game/UnkCylinder_80034854.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {

/* DebugDispCylinder (class name from RTTI): a debug cylinder that fn_802E0B7C creates and queues. */
class DebugDispCylinder : public DebugDispBase {
  public:
    DebugDispCylinder(const Fn8040Vector3 *center, const UnkRotation3 *rotation,
                      const UnkDebugColor_802E0E84 &color, int order, float halfLength,
                      float radius);
    virtual void Draw();

  private:
    /* Draws the cylinder model at center, turned by rotation in the given rotation order (see
     * fn_8001E070) and scaled to twice radius across x and y and twice halfLength along z, in color
     * (name inferred). rotation must not be null, and the cylinder clump lbl_805F06E4 must be
     * loaded and have a live, writable parent frame: Render writes the matrix into that frame
     * without checking either. */
    void Render(const Fn8040Vector3 &center, float halfLength, float radius,
                const UnkRotation3 *rotation, const UnkDebugColor_802E0E84 &color, int order);

    /* 0x08 */ UnkCylinder_80034854 m_cylinder;
    /* The rotation order passed to fn_8001E070. */
    /* 0x2C */ int m_order;
};
CHECK_SIZEOF(DebugDispCylinder, 0x30);

} // namespace System
} // namespace SonicteamUSA

#endif
