#ifndef GAME_CAMERA_CAMERAMODEGENERAL_H
#define GAME_CAMERA_CAMERAMODEGENERAL_H

#include "Game/Camera/PJSCameraMode.h"
#include "Game/Camera/PJSCameraTargetInfo.h"
#include "Game/System/BitSet.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Math/Geometry.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

namespace PJSCamera {

class CameraModeGeneral;

/* What CameraModeGeneral keeps besides its parameters, and the steps of its update (all names
 * inferred).
 *
 * The camera looks at m_center, a point above the target. The place of the eye is measured from
 * this point: m_distance along the ground and m_height along the target's up direction. An update
 * moves the eye with the target (FollowTarget), then by the sub stick (MoveByStick), and away from
 * what hides the target (AvoidObstacles). In a parallel move it only keeps the eye where it is as
 * seen from m_center (MoveParallel). At last it turns the view until m_center is near enough to the
 * middle of the screen (UpdateLook). */
struct GeneralImpl {
    /* The bits of m_flags. */
    enum Flag {
        /* The eye turns around the target. */
        FLAG_AVOIDING,
        /* Something hides the target. */
        FLAG_HIDDEN,
        /* A parallel move goes on. */
        FLAG_PARALLEL_MOVE
    };

    /* The bits of m_updateFlags. No function reads 3, 4 and 7. */
    enum UpdateFlag {
        /* The view starts anew, and FollowTarget does not look for obstacles on the way to it. */
        UPDATE_FLAG_RESET,
        /* The player uses the sub stick. */
        UPDATE_FLAG_SUB_STICK,
        /* An obstacle stopped the eye while it followed the target. */
        UPDATE_FLAG_BLOCKED,
        /* PlaceEye gave the eye a new place. */
        UPDATE_FLAG_PLACED,
        /* The place to which the sub stick would have moved the eye is not within its limits. */
        UPDATE_FLAG_STICK_REFUSED,
        /* The player moves in parallel, has begun to, or has stopped. */
        UPDATE_FLAG_PARALLEL_MOVE,
        UPDATE_FLAG_PARALLEL_MOVE_BEGAN,
        UPDATE_FLAG_PARALLEL_MOVE_ENDED
    };

    /* 0x801C4594. params must not be null. Without CameraModeParam::FLAG_USE_DEFAULT_PARAM the
     * first five members point into it, and it must outlive this object. */
    GeneralImpl(const SonicteamUSA::System::Camera::CameraModeParam *params,
                CameraModeGeneral *mode, int unitIndex);

    /* 0x801C21D4: empty. */
    void fn_801C21D4();
    /* 0x801C21D8: turns the view until m_center is on the screen within m_screenRange. */
    void UpdateLook(float dt);
    /* 0x801C2510: the faster the target runs on the ground, the smaller m_screenRange. It also gets
     * smaller while the sub stick moves the eye nearer. */
    void UpdateScreenRange(float dt);
    /* 0x801C282C: moves the eye and the look point with m_center, and the eye nearer to it when
     * there is an obstacle between them. */
    void MoveParallel(float dt);
    /* 0x801C2BE8. */
    void UpdateDistanceAndHeight();
    /* 0x801C2C24: places the eye anew when an obstacle has stopped it too far from the target, and
     * when the target has been hidden for more than a second. */
    void CheckStuck(float dt);
    /* 0x801C2DC8: when something hides the target, begins to turn the eye around the target, away
     * from it. After that the turn slows down until it ends. */
    void TurnAwayFromOccluder(float dt);
    /* All five calls expand on GameCube. The North American Xbox release places StopAvoiding
     * (0x15BBA0, called at 0x15DA69) between UpdateCenter (0x15BB10) and UpdateDistanceAndHeight
     * (0x15BBD0), which suggests a definition in CameraModeGeneral.cpp. */
    void StopAvoiding();
    /* 0x801C3314: turns away from what hides the target, but not through an obstacle. */
    void AvoidObstacles(float dt);
    /* 0x801C33CC: places the eye behind the target or, when it finds no place there, further and
     * further to both sides and at last in front of it. Returns whether it found a place. */
    bool PlaceEyeBehind();
    /* 0x801C3534: places the eye in direction from center, as far away and as high as the mode's
     * parameters allow, or where an obstacle on the way to this place stops it. When that is nearer
     * than minDistance, it changes nothing and returns false. */
    bool PlaceEye(const Vector3 &direction, const Vector3 &center, float minDistance);
    /* 0x801C36FC: moves *eye by the sub stick: up and down change the distance and the height, left
     * and right turn it around the target. */
    void MoveEyeByStick(float dt, Vector3 *eye);
    /* 0x801C3994: moves the eye by the sub stick, if it stays within its limits. */
    void MoveByStick(float dt);
    /* 0x801C3AFC: stores in *result where the eye of view should go to follow the target. direction
     * is the direction of view. */
    void GetFollowEye(Vector3 *result, const SonicteamUSA::System::Camera::CameraView &view,
                      const Vector3 &direction, float dt);
    /* 0x801C3F44. */
    void FollowTarget(float dt);
    /* 0x801C4070: takes over the target's up direction. */
    void UpdateUp();
    /* 0x801C409C: when the target's up direction has changed since the last update, takes it over
     * and places the eye behind the target. */
    void CheckWorldUp();
    /* 0x801C40EC. */
    void UpdateCenter();
    /* 0x801C4150: keeps the target's information and the update's flags for the next update. */
    void EndUpdate();
    /* 0x801C424C: reads the sub stick, and begins or ends a parallel move. */
    void UpdateInput();
    /* 0x801C4304. */
    void ClearParallelMove();
    /* 0x801C4344: starts with the view of the camera unit or, for a request with
     * CameraRequest::FLAG_RESET_START, behind the target. request must not be null. */
    void OnSwitchOn(SonicteamUSA::System::Camera::CameraRequest *request);

    /* The bodies of CameraModeGeneral's OnSwitchOff and OnInput, which forward to them (inline
     * members inferred, named like their callers).
     *
     * Matching workaround: the original's two functions call boost::scoped_ptr's operator-> out of
     * line (USA (GUPE8P) 0x801C1E1C, called at 0x801C1DB8 and 0x801C1E34) and then have no other
     * call, or set the flags inline; the operator is expanded when they reach the members directly.
     * Revisit when the original members are identified. */
    void OnSwitchOff(SonicteamUSA::System::Camera::CameraRequest *) {}
    void OnInput(int flags) {
        using SonicteamUSA::System::Camera::CameraMode;

        if (flags & CameraMode::INPUT_FLAG_SUB_STICK) {
            m_updateFlags.Set(UPDATE_FLAG_SUB_STICK);
        }
        if (flags & CameraMode::INPUT_FLAG_PARALLEL_MOVE) {
            m_updateFlags.Set(UPDATE_FLAG_PARALLEL_MOVE);
            if (!m_flags.Test(FLAG_PARALLEL_MOVE)) {
                m_updateFlags.Set(UPDATE_FLAG_PARALLEL_MOVE_BEGAN);
            }
        }
    }

    /* The first five of CameraModeParam::m_float, or the defaults: the height of m_center above the
     * target, and the limits of m_distance and m_height. When the eye is already beyond one of
     * them, following the target takes it no further. */
    /* 0x00 */ const float *m_centerHeight;
    /* 0x04 */ const float *m_minDistance;
    /* 0x08 */ const float *m_maxDistance;
    /* 0x0C */ const float *m_maxHeight;
    /* 0x10 */ const float *m_minHeight;
    /* The index of the mode's camera unit (CameraMode::m_unitIndex). */
    /* 0x14 */ int m_unitIndex;
    /* The unit's target information, which the unit owns. The constructor looks it up once, and the
     * functions use it without a check, so it must not be null and must stay where it is as long as
     * this object is used. */
    /* 0x18 */ PJSCameraTargetInfo *m_target;
    /* The same at the end of the last update. */
    /* 0x1C */ PJSCameraTargetInfo m_lastTarget;
    /* 0x70 */ CameraModeGeneral *m_mode;
    /* The view on which the update works. The mode copies it afterwards. */
    /* 0x74 */ SonicteamUSA::System::Camera::CameraView m_view;
    /* m_view before the sub stick and the turn away from an occluder moved the eye. */
    /* 0xA8 */ SonicteamUSA::System::Camera::CameraView m_viewBeforeStick;
    /* 0xDC */ BitSet32 m_flags; /* Flag */
    /* What has happened in this update, and in the last one (which no function reads). */
    /* 0xE0 */ BitSet32 m_updateFlags;     /* UpdateFlag */
    /* 0xE4 */ BitSet32 m_lastUpdateFlags; /* UpdateFlag */
    /* 0xE8 */ Vector3 m_center;
    /* 0xF4 */ float m_distance;
    /* 0xF8 */ float m_height;
    /* *m_minHeight, or less when the eye is nearer than *m_minDistance. */
    /* 0xFC */ float m_currentMinHeight;
    /* The axis around which the eye turns away from an occluder, and the speed in degrees per
     * second. */
    /* 0x100 */ Vector3 m_avoidAxis;
    /* 0x10C */ float m_avoidSpeed;
    /* For how many seconds the eye has been blocked (which nothing depends on), and the target
     * hidden. */
    /* 0x110 */ float m_blockedTime;
    /* 0x114 */ float m_hiddenTime;
    /* How far m_center may be from the middle of the screen. Half the screen's width and height
     * count as 1. m_screenRange follows m_wantedScreenRange with a limited speed. */
    /* 0x118 */ Vector2 m_wantedScreenRange;
    /* 0x120 */ Vector2 m_screenRange;
    /* Where on the screen m_center was before UpdateLook turned the view, limited to m_screenRange,
     * or 0 when the camera looks straight at m_center. No function reads it. */
    /* 0x128 */ Vector2 m_screenPosition;
    /* 0x130 */ float m_subStickY;
    /* 0x134 */ float m_subStickX;
    /* How far the sub stick has moved the eye in this update, as a share of the way that was left
     * to its limit: x along the ground, y in height. Negative when it moved it nearer or down. */
    /* 0x138 */ Vector2 m_stickShare;
    /* The place of the eye as seen from m_center during a parallel move. */
    /* 0x140 */ Vector3 m_parallelDirection;
    /* 0x14C */ float m_parallelDistance;

  private:
    /* Reconstruction safeguards: the native copy and assignment are not recovered. */
    GeneralImpl(const GeneralImpl &);
    GeneralImpl &operator=(const GeneralImpl &);
};
CHECK_OFFSETOF_GC(GeneralImpl, m_lastTarget, 0x1C);
CHECK_OFFSETOF_GC(GeneralImpl, m_mode, 0x70);
CHECK_OFFSETOF_GC(GeneralImpl, m_view, 0x74);
CHECK_OFFSETOF_GC(GeneralImpl, m_flags, 0xDC);
CHECK_OFFSETOF_GC(GeneralImpl, m_center, 0xE8);
CHECK_OFFSETOF_GC(GeneralImpl, m_avoidAxis, 0x100);
CHECK_OFFSETOF_GC(GeneralImpl, m_wantedScreenRange, 0x118);
CHECK_OFFSETOF_GC(GeneralImpl, m_stickShare, 0x138);
CHECK_OFFSETOF_GC(GeneralImpl, m_parallelDistance, 0x14C);
CHECK_SIZEOF_GC(GeneralImpl, 0x150);
CHECK_SIZEOF_PS2(GeneralImpl, 0x1F0);

/* PJSCamera::CameraModeGeneral (class name from RTTI): the camera that a stage uses by default. It
 * follows the player, who can turn it with the sub stick. Create allocates 0xB0 bytes. The virtual
 * functions are declared in the order of its vtable (0x8053C0B8). */
class CameraModeGeneral : public PJSCameraMode {
  public:
    /* 0x801C2168. params must not be null, and see GeneralImpl's constructor. */
    CameraModeGeneral(const SonicteamUSA::System::Camera::CameraModeParam *params, int unitIndex);
    /* The create function that PJSCameraFactory registers (name inferred). */
    static SonicteamUSA::System::Camera::CameraMode *
    Create(const SonicteamUSA::System::Camera::CameraModeParam *params, int unitIndex);

    /* Returns Mode::General (0x801C1D98). */
    virtual int GetId();
    /* 0x801C1E88. Does nothing without a player. */
    virtual void OnUpdate(float dt, SonicteamUSA::System::Camera::CameraRequest *request);
    /* 0x801C1E48. */
    virtual void OnSwitchOn(SonicteamUSA::System::Camera::CameraRequest *request);
    /* 0x801C1E24. Nothing happens. */
    virtual void OnSwitchOff(SonicteamUSA::System::Camera::CameraRequest *request);
    /* 0x801C1DA0. */
    virtual void OnInput(int flags);
    /* 0x801C205C. */
    virtual ~CameraModeGeneral();

    /* 0xAC */ boost::scoped_ptr<GeneralImpl> m_impl;
};
CHECK_OFFSETOF_GC(CameraModeGeneral, m_impl, 0xAC);
CHECK_SIZEOF_GC(CameraModeGeneral, 0xB0);
CHECK_SIZEOF_PS2(CameraModeGeneral, 0xE0);

} // namespace PJSCamera

#endif
