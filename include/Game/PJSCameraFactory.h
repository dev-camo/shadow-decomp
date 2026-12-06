#ifndef GAME_PJSCAMERAFACTORY_H
#define GAME_PJSCAMERAFACTORY_H

#include "Game/CameraFactory.h"
#include "layout_check.h"

namespace PJSCamera {

/* PJSCamera::PJSCameraFactory (class name from RTTI, which lists
 * SonicteamUSA::System::Camera::CameraFactory as its base). It adds no members: the task group's
 * constructor allocates 0x24 bytes for it, constructs it only when the allocation succeeds and
 * passes the result (null when the allocation fails) to fn_8000D1E0 of the object that
 * fn_80009548 returns. The virtual functions are declared in the order of its vtable
 * (0x8053C4AC). */
class PJSCameraFactory : public SonicteamUSA::System::Camera::CameraFactory {
  public:
    /* USA (GUPE8P) 0x801D048C: registers the camera mode and adjuster creators by name (behaviour
     * inferred from the names it passes). */
    PJSCameraFactory();

    /* Returns a new PJSCameraTargetInfo, or null when the allocation fails (0x801D03FC). */
    virtual SonicteamUSA::System::Camera::CameraTargetInfo *UnkSlot0();
    /* 0x801D0434. */
    virtual ~PJSCameraFactory();
};
CHECK_SIZEOF(PJSCameraFactory, 0x24);

} // namespace PJSCamera

#endif
