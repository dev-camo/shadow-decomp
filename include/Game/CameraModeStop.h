#ifndef GAME_CAMERAMODESTOP_H
#define GAME_CAMERAMODESTOP_H

#include "Game/CameraModeUser.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* SonicteamUSA::System::Camera::CameraModeStop (class name from RTTI): a camera mode that copies
 * the current camera points when entered and holds them unchanged on update. Adds no members
 * (Create allocates 0xAC bytes at 0x800092EC); its vtable is at 0x8051C43C. */
class CameraModeStop : public CameraMode {
  public:
    CameraModeStop(const UnkCameraModeParams_8000EBB0 *params, int arg1)
        : CameraMode(params, arg1) {}
    /* Returns -0x400 (0x800092CC). */
    virtual int UnkSlot0();
    /* Does nothing (0x800095B4). */
    virtual void UnkSlot1(CameraRequest *entry, float arg1);
    /* Copies the points and the roll of the camera manager's first view into m_points
     * (0x80009330). */
    virtual void UnkSlot2(CameraRequest *entry);
    /* Does nothing (0x8000932C). */
    virtual void UnkSlot3(CameraRequest *entry);
    virtual ~CameraModeStop();

    /* Creates a mode with new (0x800092D4; name inferred). CameraFactory's constructor
     * (0x8000BD6C) registers it with the id -0x400 and the name "Stop". */
    static CameraMode *Create(const UnkCameraModeParams_8000EBB0 *params, int arg1);
};
CHECK_SIZEOF(CameraModeStop, 0xAC);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

#endif
