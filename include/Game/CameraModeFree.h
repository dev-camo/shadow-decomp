#ifndef GAME_CAMERAMODEFREE_H
#define GAME_CAMERAMODEFREE_H

#include "Game/PJSCameraMode.h"
#include "layout_check.h"

namespace PJSCamera {

/* PJSCamera::CameraModeFree (class name from RTTI): a camera mode that moves and turns with the
 * floats and bits of the first element of fn_80051734's object. Create allocates 0xB0 bytes.
 * The virtual functions are declared in the order of its vtable (0x8053C078). */
class CameraModeFree : public PJSCameraMode {
  public:
    /* Defined in the class (inferred): Create constructs the mode in place (0x801C18BC-0x801C18D0)
     * and the file has no out-of-line copy. */
    CameraModeFree(const SonicteamUSA::System::Camera::CameraModeParam *params, int arg1)
        : PJSCameraMode(params, arg1), m_moveSpeed(2.5f) {}
    /* Creates a mode with new (0x801C188C; name inferred). PJSCameraFactory's constructor
     * registers it with the id 1 and the name "Free" (0x801D04E8). */
    static SonicteamUSA::System::Camera::CameraMode *
    Create(const SonicteamUSA::System::Camera::CameraModeParam *params, int arg1);

    /* Returns 1, the id of this mode in PJSCameraFactory (0x801C1884). */
    virtual int UnkSlot0();
    /* 0x801C1A68. */
    virtual void UnkSlot1(SonicteamUSA::System::Camera::CameraRequest *entry, float arg1);
    /* 0x801C1998. */
    virtual void UnkSlot2(SonicteamUSA::System::Camera::CameraRequest *entry);
    /* 0x801C18EC. */
    virtual void UnkSlot3(SonicteamUSA::System::Camera::CameraRequest *entry);
    /* 0x801C1D40. */
    virtual ~CameraModeFree();

    /* The factor of UnkSlot1's movement (2.5 after construction). The E3 2005 prototype (G9SJ8P)
     * displays it as "Move Speed" (0x80219CB0; name inferred from this label). */
    /* 0xAC */ float m_moveSpeed;
};
CHECK_OFFSETOF(CameraModeFree, m_moveSpeed, 0xAC);
CHECK_SIZEOF(CameraModeFree, 0xB0);

} // namespace PJSCamera

#endif
