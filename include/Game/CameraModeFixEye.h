#ifndef GAME_CAMERAMODEFIXEYE_H
#define GAME_CAMERAMODEFIXEYE_H

#include "Game/CameraModeUser.h"
#include "Game/PJSCameraMode.h"
#include "layout_check.h"

namespace PJSCamera {

/* PJSCamera::CameraModeFixEye (class name from RTTI): a camera mode that keeps its start point and
 * takes its end point from the object that fn_801C0B98 returns. It adds no members (Create
 * allocates 0xAC bytes). The virtual functions are declared in the order of its vtable
 * (0x8053BF78). */
class CameraModeFixEye : public PJSCameraMode {
  public:
    /* 0x801C0C3C. */
    CameraModeFixEye(const UnkCameraModeParams_8000EBB0 *params, int arg1);
    /* Creates a mode with new (0x801C0AE8; name inferred). PJSCameraFactory's constructor
     * registers it with the id 7 (0x801D0574). */
    static SonicteamUSA::System::Camera::CameraMode *Create(const UnkCameraModeParams_8000EBB0 *params,
                                                            int arg1);

    /* Returns 7, the id of this mode in PJSCameraFactory (0x801C0AE0). */
    virtual int UnkSlot0();
    /* 0x801C0B40. */
    virtual void UnkSlot1(UnkCameraModeEntry_801CCBF4 *entry, float arg1);
    /* Do nothing (0x801C0B3C, 0x801C0B38). */
    virtual void UnkSlot2(UnkCameraModeEntry_801CCBF4 *entry);
    virtual void UnkSlot3(UnkCameraModeEntry_801CCBF4 *entry);
    /* 0x801C0BE4. */
    virtual ~CameraModeFixEye();
};
CHECK_SIZEOF(CameraModeFixEye, 0xAC);

} // namespace PJSCamera

#endif
