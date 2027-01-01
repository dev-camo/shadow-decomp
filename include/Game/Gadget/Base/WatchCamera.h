#ifndef GAME_GADGET_BASE_WATCHCAMERA_H
#define GAME_GADGET_BASE_WATCHCAMERA_H

#include "Game/Camera/CameraModeUser.h"
#include "Game/Camera/ExternalCameraRequest.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/System/BitSet.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Effect {
namespace System {
class EffectElement;
} // namespace System
} // namespace Effect

namespace WatchCamera {

/* WatchCamera::Sight (class name from RTTI): the marker of the point the camera aims at, an effect
 * that follows the position (behaviour inferred). The gadget creates it with new and owns it
 * through a shared pointer. Method names are inferred. */
class Sight {
  public:
    /* Bit indices in m_flags (name inferred from Show and Hide). */
    enum Flag { FLAG_HIDDEN = 3 };

    /* Copies the position and tries to start STAGE_EFFECT_TARGET_1 at it (the original passes the
     * argument, not the copy, to PlayStageEffect); when the effect exists, it follows the copy. */
    Sight(const Vector3 *position);
    /* Stops the effect when it still exists. */
    ~Sight();

    /* Stops the current effect when it still exists, then tries to start effect id at the
     * position; when the new effect exists, it follows the position. */
    void SetEffect(int id);
    /* Switches to STAGE_EFFECT_TARGET_1 (SetEffect), the one the gadget shows while it searches,
     * and calls Hide again when FLAG_HIDDEN is set. */
    void SetSearchEffect();
    /* Switches to STAGE_EFFECT_TARGET_2 (SetEffect), the one the gadget shows after CanSeeTarget
     * has returned true in STATE_SEARCHING (also when there was no target to test), and calls Hide
     * again when FLAG_HIDDEN is set. */
    void SetFoundEffect();
    /* Show or hide the effect when it still exists. Show clears FLAG_HIDDEN and Hide sets it. */
    void Show();
    void Hide();
    /* Copies the position. */
    void SetPosition(const Vector3 *position);
    /* The gadget calls this every frame; its body compiles to nothing (the guard around the call
     * remains). */
    void Update() {}

    /* 0x00 */ Vector3 m_position;
    /* 0x0C */ BitSet32 m_flags; /* Flag bits */
    /* 0x10 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
};
CHECK_SIZEOF_GC(Sight, 0x18);
CHECK_SIZEOF_PS2(Sight, 0x20);

/* WatchCamera::Monitor (class name from RTTI): a second instance of the model WATCHCAMERA.BIN that
 * the gadget shows from StartCamera to StopCamera, placed in front of the camera (behaviour
 * inferred). The gadget creates it with new and owns it through a shared pointer. Method names are
 * inferred. */
class Monitor {
  public:
    /* Loads the model and passes 1 to its CreateModel (the gadget passes 0 for its own). */
    Monitor();
    ~Monitor();

    /* When there is a model: places it at camera unit 0's matrix, moved 1.1 units from the camera's
     * position towards the look point of its view (not moved when the two are too close to
     * normalise their difference, which Vector3::Normalize then zeroes), with the x and y axes
     * scaled by twice the x and y of the view window of CameraScreenManager's camera times 1.1 (the
     * code of RainEffect's UpdateModelMatrix). dt is not used. */
    void Update(float dt);
    /* Hide and show the model when there is one. The gadget does the same with its own model when
     * its camera starts and stops. */
    void Hide();
    void Show();

    /* 0x0 */ boost::shared_ptr<GadgetModelInfo> m_model;
};
CHECK_SIZEOF(Monitor, 0x8);

/* The gadget parameters in the order of the descriptor's table (the field names are the table's).
 * posX to posZ offset the collision box from the gadget's position (the offset is not turned with
 * the gadget), angX to angZ are the box's rotation in degrees, and width, height and depth are
 * passed to the box's SetSize. lookPosX to lookPosZ offset the point the camera looks at from the
 * gadget's position in the same way. The look angles are not read in this file. */
struct SetWatchCameraParams {
    SetWatchCameraParams()
        : posX(0.0f), posY(0.0f), posZ(0.0f), angX(0.0f), angY(0.0f), angZ(0.0f), width(10.0f),
          height(10.0f), depth(10.0f), lookPosX(0.0f), lookPosY(0.0f), lookPosZ(0.0f),
          lookAngX(0.0f), lookAngY(0.0f), lookAngZ(0.0f) {}

    /* 0x00 */ float posX;
    /* 0x04 */ float posY;
    /* 0x08 */ float posZ;
    /* 0x0C */ float angX;
    /* 0x10 */ float angY;
    /* 0x14 */ float angZ;
    /* 0x18 */ float width;
    /* 0x1C */ float height;
    /* 0x20 */ float depth;
    /* 0x24 */ float lookPosX;
    /* 0x28 */ float lookPosY;
    /* 0x2C */ float lookPosZ;
    /* 0x30 */ float lookAngX;
    /* 0x34 */ float lookAngY;
    /* 0x38 */ float lookAngZ;
};
CHECK_SIZEOF(SetWatchCameraParams, 0x3C);

/* WatchCamera::SetWatchCamera (class name from RTTI; the gadget's descriptor is "WATCH CAMERA"): a
 * surveillance camera, as the English texts of stage 600 call it (behaviour inferred). While a
 * player is in its collision box, the gadget runs a camera mode at its position that looks at the
 * look position, shows the monitor model instead of its own and moves the sight around. While
 * FLAG_CAMERA_ACTIVE is set, the camera stops in the first update without one. ResetFromOwner
 * clears that bit (ReadOwner) without releasing the request and the camera mode, so a camera that
 * is running then is not stopped by that check, and the next player in the box makes it call
 * StartCamera again, which creates another camera mode and another request without releasing the
 * earlier ones. Once CanSeeTarget has returned true in each update until the 2-second timer is at
 * most 0 (a false result returns to searching), the gadget shoots towards the sight for one second
 * without calling CanSeeTarget, at most once per update and at least 1/12 second apart, unless the
 * camera stops first. Method and member names are inferred. */
class SetWatchCamera : public Gadget {
  public:
    /* State values (names inferred from UpdateBody, OnCollision, and ReadOwner). */
    enum State {
        STATE_START = 0,
        STATE_INACTIVE = 1,
        STATE_SEARCHING = 2,
        /* Entered after CanSeeTarget returns true in STATE_SEARCHING (also when there is no target
         * to test); returns to STATE_SEARCHING if lost or enters STATE_SHOOTING after 2 s. */
        STATE_TRACKING = 3,
        STATE_SHOOTING = 4,
        /* Empty case in UpdateBody; never assigned. */
        STATE_UNUSED_5 = 5
    };

    /* State values for WanderSight (names inferred from WanderSight). */
    enum SightState { SIGHT_STATE_PICK_GOAL = 0, SIGHT_STATE_MOVE_TO_GOAL = 1 };

    /* Bit indices in m_flags (names inferred from UpdateBody, OnCollision, and constructor).
     * ReadOwner clears all bits. */
    enum Flag {
        /* Set on entering STATE_SHOOTING; cleared on leaving it, on StartCamera, and on stop. */
        FLAG_SHOOTING = 0,
        /* Cleared at the start of each UpdateBody and set by OnCollision for accepted hits. */
        FLAG_TOUCHED = 1,
        /* Set when OnCollision starts the camera and cleared when UpdateBody stops it. */
        FLAG_CAMERA_ACTIVE = 2,
        /* Set once in the constructor after ReadOwner (cleared for good by ResetFromOwner); polls
         * MOTION_EVENT_SOUND_FRAME to play its sound id. */
        FLAG_PLAY_MOTION_SOUND = 4
    };

    SetWatchCamera(Task *parent, SetAdapter *owner);
    virtual ~SetWatchCamera();
    virtual void UpdateBody(float dt);
    /* Calls m_charCollision's DrawDebug when m_charCollision is not null and draws a debug cross of
     * half length 20 at the look position; dt is not used. */
    virtual void UpdateDebug(float dt);
    /* Calls ReadOwner (which clears all flags but leaves a running camera mode and its request in
     * place), then places the model, calls the model's UpdateMotion when there is a model, and
     * places the collision object. */
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Enemy root. */
    static void Create(SetAdapter *owner);
    /* Requests WATCHCAMERA.BIN. */
    static void Initialize();
    /* The descriptor's unload hook; does nothing. */
    static void Finalize();

    /* Copies the owner's position and rotation, and its parameters only when the owner's parameter
     * size equals sizeof(SetWatchCameraParams), 0x3C (SetAdapter::GetParams; otherwise they keep
     * their values). Then sets the state to STATE_START, the timers and sight speed to 0, the
     * sight state to SIGHT_STATE_PICK_GOAL, clears all flags (including FLAG_CAMERA_ACTIVE and
     * FLAG_PLAY_MOTION_SOUND) and zeroes the sight's velocity. */
    void ReadOwner(SetAdapter *owner);
    /* When there is a model, places it at the character info's matrix. */
    void UpdateModelMatrix();
    /* When m_charCollision is not null, places its collision object: the position offset by the
     * gadget's position, the angles converted to radians, and the size (passed with -2, as
     * RainEffect passes its size). */
    void UpdateColli();
    /* The collision callback of m_charCollision: when a player is in the box, starts the camera
     * unless FLAG_CAMERA_ACTIVE is set (then also hides the model when there is one, sets
     * STATE_SEARCHING, clears FLAG_SHOOTING and sets FLAG_CAMERA_ACTIVE), and sets FLAG_TOUCHED. */
    void OnCollision(ColliDetectArgs &args);
    /* Creates the camera mode with OnCameraUpdate as its callback and a request for it, and shows
     * the monitor and the sight when they exist. */
    void StartCamera();
    /* Releases the request, and the camera mode when there is one, and hides the monitor and the
     * sight when they exist. */
    void StopCamera();
    /* The camera mode's callback: when there is a camera mode, sets its eye to the gadget's
     * position and its look point to the look position. */
    void OnCameraUpdate(CameraUpdateEventArgs &args);
    /* When the character info that PlayerManager::GetPlayer finds for g_player1Id still exists (its
     * weak pointer locks), copies its position to m_targetPosition and returns false when
     * FindNearestHit returns a result with a hit for the segment from the gadget to it (the result
     * is then deleted); otherwise returns true. That includes the case where the weak pointer does
     * not lock: m_targetPosition then keeps its earlier value (this file sets it only here), which
     * is uninitialised until a lock has succeeded, because its default constructor leaves it unset.
     * In that case the update still enters STATE_TRACKING from STATE_SEARCHING, or does not return
     * from STATE_TRACKING to STATE_SEARCHING (it still moves on to STATE_SHOOTING when the timer is
     * at most 0), and while the update stays in STATE_TRACKING, MoveSightToTarget moves the sight
     * towards that position when there is a sight. */
    bool CanSeeTarget();
    /* Shoots a bullet of Weapon::Kind::GunBattery (Weapon::Bullet::Create) from 20 units below the
     * gadget in the direction of the sight (the zero vector when the sight is too close to
     * normalise the difference; the sight is not checked for null). Then tries to play
     * SE_Z8064_MONITORCAMERA3 and returns 1/12, the time until the next shot. */
    float Shoot();
    /* SIGHT_STATE_PICK_GOAL: picks a goal at a random angle about the y axis and a random distance
     * up to 60 from the position of the character info that PlayerManager::GetPlayerByUser finds
     * (uninitialised when there is none or its weak pointer does not lock), and sets the sight's
     * velocity to the unit vector towards the goal times 0.8 (the zero vector when the goal is too
     * close to normalise the difference, Vector3::Normalized normalising a copy with
     * Vector3::Normalize). SIGHT_STATE_MOVE_TO_GOAL: adds the velocity to the sight position, then
     * returns to SIGHT_STATE_PICK_GOAL when the new position is at most 5 units from the goal. In
     * both states, then passes the sight position to the sight when there is one. */
    void WanderSight();
    /* When there is a sight: adds 0.02 to m_sightSpeed (capped at 1), then moves the sight position
     * by that fraction of its offset to m_targetPosition (uninitialised until CanSeeTarget's first
     * successful lock) and passes it to the sight. */
    void MoveSightToTarget();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::shared_ptr<GadgetCharCollision> m_charCollision;
    /* The model's motion, whose sound events the update plays. */
    /* 0x48 */ boost::weak_ptr<_stMtnPlayWork> m_motion;
    /* 0x50 */ State m_state;
    /* 0x54 */ SetWatchCameraParams m_params;
    /* 0x90 */ float m_timer; /* the time left in STATE_TRACKING and STATE_SHOOTING */
    /* 0x94 */ float m_shotTimer;
    /* 0x98 */ BitSet32 m_flags; /* Flag bits */
    /* 0x9C */ boost::weak_ptr<PJSCamera::ExternalCameraRequest> m_cameraRequest;
    /* 0xA4 */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraModeUser> m_cameraMode;
    /* Uninitialised until CanSeeTarget's first successful lock. */
    /* 0xAC */ Vector3 m_targetPosition;
    /* 0xB8 */ boost::shared_ptr<Monitor> m_monitor;
    /* 0xC0 */ SightState m_sightState; /* the state of WanderSight */
    /* The fraction MoveSightToTarget moves, up to 1; set to 0 when STATE_TRACKING is entered. */
    /* 0xC4 */ float m_sightSpeed;
    /* 0xC8 */ Vector3 m_sightVelocity;
    /* 0xD4 */ Vector3 m_sightGoal;
    /* 0xE0 */ Vector3 m_sightPosition;
    /* 0xEC */ boost::shared_ptr<Sight> m_sight;
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF_GC(SetWatchCamera, 0xF8);
CHECK_SIZEOF_PS2(SetWatchCamera, 0x110);

} // namespace WatchCamera

#endif
