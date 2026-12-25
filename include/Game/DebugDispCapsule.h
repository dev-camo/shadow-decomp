#ifndef GAME_DEBUGDISPCAPSULE_H
#define GAME_DEBUGDISPCAPSULE_H

#include "Game/DebugDispBase.h"
#include "Game/UnkCapsule_80030A5C.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {

/* DebugDispCapsule (class name from RTTI): a debug capsule, created by DrawDebugCapsule. */
class DebugDispCapsule : public DebugDispBase {
  public:
    DebugDispCapsule(const Vector3 &center, const UnkRotation3 &rotation, const ColorARGB &color,
                     int order, float halfLength, float radius);
    virtual void Draw();

  private:
    /* Draws the capsule model at center, turned by rotation in the given rotation order (see
     * fn_8001E070), in color (name inferred). The model's parts are the children of the first child
     * of the clump's frame: the two end caps, moved to -halfLength and +halfLength along z and
     * scaled to twice radius, then the body, scaled to twice radius across x and y and twice
     * halfLength along z (part roles inferred from the transforms). The model must be loaded and
     * have a live, writable parent frame with a child that has three children: Render writes to
     * those frames without checking any of them. */
    void Render(const Vector3 &center, float halfLength, float radius, const UnkRotation3 &rotation,
                const ColorARGB &color, int order);

    /* 0x08 */ UnkCapsule_80030A5C m_capsule;
    /* The rotation order passed to fn_8001E070. */
    /* 0x2C */ int m_order;
};
CHECK_SIZEOF(DebugDispCapsule, 0x30);

} // namespace System
} // namespace SonicteamUSA

#endif
