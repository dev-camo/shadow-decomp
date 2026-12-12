#ifndef GAME_CAMERAMODESTOP_H
#define GAME_CAMERAMODESTOP_H

#include "Game/CameraModeUser.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* SonicteamUSA::System::Camera::CameraModeStop (class name from RTTI). Recovered view: only the
 * create function is declared; the class adds no members (Create allocates 0xAC bytes at 0x800092EC) and its
 * vtable is at 0x8051C43C, with UnkSlot0 returning -0x400 (0x800092CC). */
class CameraModeStop : public CameraMode {
  public:
    /* Creates a mode with new (0x800092D4; name inferred). CameraFactory's constructor
     * (0x8000BD6C) registers it with the id -0x400 and the name "Stop". */
    static CameraMode *Create(const UnkCameraModeParams_8000EBB0 *params, int arg1);
};
CHECK_SIZEOF(CameraModeStop, 0xAC);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

#endif
