#ifndef GAME_CAMERA_CAMERAMODE_H
#define GAME_CAMERA_CAMERAMODE_H

#include "Game/Camera/CameraModeParam.h"
#include "Game/Camera/CameraView.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {
class CameraRequest;

/* The ids of the engine's own camera modes. The enumerators are the names that CameraFactory
 * registers with them; the name of the type is inferred. */
namespace Mode {
enum Id { Stop = -0x400, MtnViewer, User };
} // namespace Mode

/* SonicteamUSA::System::Camera::CameraMode (class name from RTTI): a way of leading a camera. A
 * mode works out a view, and its camera unit shows that view while a request for the mode is the
 * unit's current one (see CameraRequest).
 *
 * All member names are inferred. The update and the switches are called after the arguments that
 * CameraModeUser gives its callbacks, UpdateEventArgs and SwitchEventArgs; their request is never
 * null. The virtual functions are declared in the order of the vtable. */
class CameraMode {
  public:
    /* The flags of OnInput. */
    enum InputFlag { INPUT_FLAG_SUB_STICK = 0x1, INPUT_FLAG_PARALLEL_MOVE = 0x2 };

    /* 0x00 */ CameraView m_view;
    /* 0x34 */ CameraModeParam m_params;
    /* The index of the mode's camera unit. The modes that follow a player also use it as the number
     * of the player's user. */
    /* 0xA0 */ int m_unitIndex;
    /* How many more times the mode was switched on than off. */
    /* 0xA4 */ int m_switchOnCount;
    /* 0xA8: vtable */

    /* params may be null: the mode keeps the default parameters then. */
    CameraMode(const CameraModeParam *params, int unitIndex);

    /* The id under which the class is registered in the camera factory. */
    virtual int GetId() = 0;
    virtual void OnUpdate(float dt, CameraRequest *request) = 0;
    virtual void OnSwitchOn(CameraRequest *request) = 0;
    virtual void OnSwitchOff(CameraRequest *request) = 0;
    /* The stage camera calls this while the player moves the sub stick or has the status
     * ParallelMove. Only PJSCamera::CameraModeGeneral uses it. The body stands in the class: the
     * first copy (0x80008D48) is in CameraModeMtnViewer's file. */
    virtual void OnInput(int flags) {}
    virtual ~CameraMode();

    /* A mode can serve several requests. Only the first SwitchOn calls OnSwitchOn, and only the
     * last SwitchOff calls OnSwitchOff. */
    void SwitchOff(CameraRequest *request);
    void SwitchOn(CameraRequest *request);
    void Update(float dt, CameraRequest *request);

    /* Set parts of the view through the function of the same name of m_view (names inferred).
     * SetEye, SetLook, SetRoll and SetViewAngles call an inline function of the view, so this
     * compiler does not expand them. The game has their copies behind the camera manager's
     * functions of the same names, of which the linker removed all but SetRoll: SetLook at USA
     * (GUPE8P) 0x8000DB50, SetEye at 0x8000DB78, SetRoll at 0x8000DAB0, SetViewAngles at
     * 0x8000D968.
     *
     * Matching workaround: SetPoints, SetAngles and SetViewAngle are inferred inline functions, of
     * which no copy is known. Where they are used, the smart pointer's operator-> in front of the
     * view's function stays a call (0x8000DA1C, called by ApplyCameraMotionToMode for example):
     * this compiler does not expand the calls in the object expression and the arguments of an
     * inline call that is a whole statement. A direct call of the view's function expands
     * operator->. Revisit if a build with a copy turns up. */
    void SetPoints(const Vector3 &eye, const Vector3 &look) {
        m_view.SetPoints(eye, look);
    }
    void SetEye(const Vector3 &eye) {
        m_view.SetEye(eye);
    }
    void SetLook(const Vector3 &look) {
        m_view.SetLook(look);
    }
    void SetAngles(const Angle3 &angles) {
        m_view.SetAngles(angles);
    }
    void SetRoll(float roll) {
        m_view.SetRoll(roll);
    }
    void SetViewAngle(float angle) {
        m_view.SetViewAngle(angle);
    }
    void SetViewAngles(const ViewAngles &angles) {
        m_view.SetViewAngles(angles);
    }
    int GetUnitIndex() const {
        return m_unitIndex;
    }
};
CHECK_SIZEOF(CameraMode, 0xAC);

/* Creates the camera mode that the camera manager's factory has under id, from params, for the unit
 * with the index unitIndex. The unit keeps a weak pointer to it. params may be null: the mode keeps
 * the default parameters then. id must have a create function. (Names inferred. These two are free
 * functions: the North American Xbox release passes the arguments of this one on the stack
 * (0x2B930).) */
boost::shared_ptr<CameraMode> CreateCameraMode(int id, const CameraModeParam *params,
                                               int unitIndex);
/* Gives up the caller's pointer to the mode. The last one deletes it. */
void ReleaseCameraMode(boost::shared_ptr<CameraMode> &mode);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

#endif
