#ifndef GAME_PJSCAMERAFACTORY_H
#define GAME_PJSCAMERAFACTORY_H

#include <dolphin/types.h>
#include "layout_check.h"

class UnkCameraModeParams_8000EBB0;
class UnkCameraParams_8000B31C;

namespace SonicteamUSA {
namespace System {
namespace Camera {

class CameraAdjust;
class CameraMode;

/* Placeholder for the 0x54-byte object constructed by fn_8029031C and returned by
 * PJSCameraFactory's virtual slot 0 (USA 0x801D03FC). */
class UnkCamera_8029031C {
  public:
    UnkCamera_8029031C();

    /* 0x00 */ u8 field_0x0[0x54];
};
CHECK_SIZEOF(UnkCamera_8029031C, 0x54);

typedef CameraMode *(*CameraModeCreateFn)(const UnkCameraModeParams_8000EBB0 *params, int arg1);
typedef CameraAdjust *(*CameraAdjustCreateFn)(const UnkCameraParams_8000B31C &params);

/* SonicteamUSA::System::Camera::CameraFactory (class name from RTTI): base camera factory
 * constructed by fn_8000BD6C and destroyed by fn_8000BB44. Size (0x24) from UnkTaskGroup_801D0A78's
 * allocation (0x801D0A94 in USA). Method names are inferred. */
class CameraFactory {
  public:
    CameraFactory();
    virtual UnkCamera_8029031C *CreateCamera() = 0;
    virtual ~CameraFactory();

    void RegisterMode(int id, const char *name, CameraModeCreateFn create, int flags);
    void RegisterAdjust(int id, const char *name, CameraAdjustCreateFn create);

    /* 0x04 */ u8 field_0x4[0x24 - 0x4];
};
CHECK_SIZEOF(CameraFactory, 0x24);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

namespace PJSCamera {

/* PJSCamera::PJSCameraFactory (class name from RTTI, with CameraFactory as base): registers all
 * game camera modes and adjusters in its constructor (USA 0x801D048C). */
class PJSCameraFactory : public SonicteamUSA::System::Camera::CameraFactory {
  public:
    PJSCameraFactory();
    virtual SonicteamUSA::System::Camera::UnkCamera_8029031C *CreateCamera();
    virtual ~PJSCameraFactory();
};
CHECK_SIZEOF(PJSCameraFactory, 0x24);

} // namespace PJSCamera

#endif
