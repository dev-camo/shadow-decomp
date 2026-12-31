#ifndef GAME_CAMERA_CAMERAADJUST_H
#define GAME_CAMERA_CAMERAADJUST_H

#include "Game/Camera/CameraAdjustParam.h"
#include "Game/Camera/CameraView.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {
class CameraMode;

/* SonicteamUSA::System::Camera::CameraAdjust (class name from RTTI): leads the camera from the view
 * that it had to the view of a new mode, within the times of its parameters. The derived classes
 * (PJSCamera::AdjustLinerWorld and its sisters) decide how the eye and the look point move.
 *
 * m_status, m_currentSec, m_positionRate and m_aovRate are named after the labels "Status",
 * "SecCur", "RP" and "RA" in the camera window of the E3 2005 prototype (G9SJ8P, 0x8000D12C), which
 * also prints the two times, as "P" and "A". The other names are inferred.
 *
 * The virtual functions are declared in the order of the vtable. The last one, GetPositionRate and
 * GetAovRate stand among the other functions of the class in the game, where the copies of inline
 * functions would stand behind them, so they are defined in the source file. */
class CameraAdjust {
  public:
    /* An enumeration in the original too: each of the three states is a word in the GameCube
     * releases and a single byte in the PS2 release (SLUS-21261, read at 0x2B2DB8, 0x2B2DD4 and
     * 0x2B2DF0), as the enumerations of the two compilers are. */
    enum Status { STATUS_NOT_STARTED, STATUS_RUNNING, STATUS_DONE };

    CameraAdjust(const CameraAdjustParam &params);

    /* Starts to lead the camera from view to the view of mode. A part whose time is below 0.0001
     * (IsZero) is done at once. When both parts are, the adjustment itself still runs until the
     * next Update. */
    void Start(const CameraView *view, CameraMode *mode);
    /* Goes on by dt and returns the view to use: the one in between, or the mode's own when no
     * adjustment is running. A part is done when the time since the start exceeds its own. */
    CameraView *Update(float dt, CameraMode *mode);
    /* Sets the view angles between those of the start and those of the mode, by m_aovRate. */
    void UpdateViewAngles(CameraMode *mode);
    /* Turns the up direction from that of the start towards that of the mode, by m_positionRate.
     * Does nothing when the two are nearly the same. */
    void UpdateUp(CameraMode *mode);

    /* 0x00 */ Status m_status;
    /* 0x04 */ CameraAdjustParam m_params;
    /* 0x30 */ CameraView m_startView;
    /* The view in between. */
    /* 0x64 */ CameraView m_view;
    /* The time since the start. */
    /* 0x98 */ float m_currentSec;
    /* How much of the way is done, from 0 to 1: that of the eye, the look point and the up
     * direction, and that of the view angles. */
    /* 0x9C */ float m_positionRate;
    /* 0xA0 */ float m_aovRate;
    /* The states of the same two parts. Update ends the adjustment when both are done. */
    /* 0xA4 */ Status m_positionStatus;
    /* 0xA8 */ Status m_aovStatus;
    /* 0xAC: vtable */

    /* The id under which the class is registered in the camera factory. */
    virtual int GetId() = 0;
    virtual void OnStart(const CameraView *view, CameraMode *mode) = 0;
    /* Sets the eye, the look point and the roll of m_view. */
    virtual void AdjustPoints(CameraMode *mode, float dt) = 0;
    /* The rate for the time currentSec of a part that takes sec: their quotient. */
    virtual float GetPositionRate(float currentSec, float sec);
    virtual float GetAovRate(float currentSec, float sec);
    virtual ~CameraAdjust();
    /* Does nothing, and nothing calls it. */
    virtual void UnkSlot6();
};
CHECK_SIZEOF(CameraAdjust, 0xB0);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

#endif
