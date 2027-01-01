#ifndef GAME_CAMERA_CAMERAMODEMTNVIEWER_H
#define GAME_CAMERA_CAMERAMODEMTNVIEWER_H

#include "Game/Camera/CameraMode.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* SonicteamUSA::System::Camera::CameraModeMtnViewer (class name from RTTI): a camera that the
 * player of the first pad leads freely, by its name for a viewer of motions. */
class CameraModeMtnViewer : public CameraMode {
  public:
    CameraModeMtnViewer(const CameraModeParam *params, int unitIndex)
        : CameraMode(params, unitIndex) {}
    /* The create function that CameraFactory registers (name inferred). */
    static CameraMode *Create(const CameraModeParam *params, int unitIndex);

    /* Defined in the class: the copy (0x80008D40) stands before that of CameraMode's OnInput. The
     * compiler emits the inline virtual functions with the vtable, in the order of the slots
     * (measured). */
    virtual int GetId() {
        return Mode::MtnViewer;
    }
    virtual void OnUpdate(float dt, CameraRequest *request);
    virtual void OnSwitchOn(CameraRequest *request);
    virtual void OnSwitchOff(CameraRequest *request);
    virtual ~CameraModeMtnViewer();
};
CHECK_SIZEOF_GC(CameraModeMtnViewer, 0xAC);
CHECK_SIZEOF_PS2(CameraModeMtnViewer, 0xD0);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

#endif
