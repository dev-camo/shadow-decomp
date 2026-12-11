#ifndef GAME_DEBUGDISPSPHERE_H
#define GAME_DEBUGDISPSPHERE_H

#include "Game/DebugDispBase.h"
#include "Game/UnkSphere_80035CEC.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {

/* DebugDispSphere (class name from RTTI): a debug sphere that fn_802E0E84 creates and queues. */
class DebugDispSphere : public DebugDispBase {
  public:
    /* center and color are copied (the sphere geometry and the base keep their own copies). */
    DebugDispSphere(const Fn8040Vector3 &center, const UnkDebugColor_802E0E84 &color, float radius);
    virtual void Draw();

  private:
    /* Draws the sphere model at center, scaled by twice the radius on all three axes, in color
     * (name inferred). The sphere clump lbl_805F06DC must be loaded and have a live, writable
     * parent frame: Render writes the matrix into that frame without checking either. */
    void Render(const Fn8040Vector3 &center, const UnkDebugColor_802E0E84 &color, float radius);

    /* 0x08 */ UnkSphere_80035CEC m_sphere;
};
CHECK_SIZEOF(DebugDispSphere, 0x18);

} // namespace System
} // namespace SonicteamUSA

#endif
