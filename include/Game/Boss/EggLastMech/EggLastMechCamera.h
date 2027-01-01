#ifndef GAME_BOSS_EGGLASTMECH_EGGLASTMECHCAMERA_H
#define GAME_BOSS_EGGLASTMECH_EGGLASTMECHCAMERA_H

#include "Game/Camera/CameraModeUser.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

struct KeyFrameMotion;

namespace Boss {
namespace Camera {
class Lamborghini;
}
} // namespace Boss

namespace PJSCamera {
class ExternalCameraRequest;
}

namespace EggLastMech {

class EggLastMech;
class CameraTask;

/* EggLastMech::EggLastMechCamera (class name from the RTTI names of the boost::bind objects that
 * bind its members, at USA (GUPE8P) 0x8050C188 and 0x8050C274): the boss's camera, defined in
 * EggLastMechCamera.cpp. It owns a Boss::Camera::Lamborghini that frames the player and the
 * boss, stops it while the player is close to the world origin in the horizontal plane, and plays
 * camera motions from the resources through an external camera request. Method and member names are
 * inferred, and so are the parts of the signatures the bytes do not fix: the const references of
 * PlayMotion, the bool returns and the non-const getters. The callers of PlayMotion (USA (GUPE8P)
 * 0x80311F90, 0x80311FB0, 0x80311FCC, 0x8031221C and 0x8031225C) pass a position and the rotation
 * 0xC bytes after it, or g_zeroVector and g_zeroRotation. Unchecked contracts: m_mech must stay
 * valid for the camera's lifetime (the boss holds the camera at its 0xF4 and deletes it in its
 * destructor), and the Lamborghini camera must exist wherever it is used. The camera mode's
 * callbacks hold this object's address; the destructor ends the external request first, but nothing
 * clears the callbacks if the mode outlives the camera. */
class EggLastMechCamera {
  public:
    /* Creates the Lamborghini camera for the player and the boss and starts it, then creates the
     * CameraTask that updates this camera and links the two: it points the task's owner slot at
     * m_task and stores the task through it (the task's constructor leaves the slot null). mech
     * must be non-null. Both objects come from the global operator new, which retries or throws
     * instead of returning null, so the null tests after the allocations never skip anything. If
     * they did, the setters would be skipped while Start is still called, and m_task would stay
     * unset. */
    explicit EggLastMechCamera(EggLastMech *mech);
    ~EggLastMechCamera();

    /* Applies the camera motion at m_frame to m_cameraMode, placed by m_matrix (does nothing while
     * m_motion is null). m_cameraMode is passed on unchecked: PlayMotion requires a live mode
     * whenever it stores a motion. */
    void ApplyMotion();
    void OnSwitchOn(SonicteamUSA::System::Camera::CameraModeUser::SwitchEventArgs &args);
    void OnUpdate(SonicteamUSA::System::Camera::CameraModeUser::UpdateEventArgs &args);
    /* The remaining frames of the motion (at 60 frames per second; Update advances m_frame by
     * 60.0f * dt), or 0 when none is playing. */
    float GetRemainingTime();
    /* True once the motion has ended (or before one is played). */
    bool IsMotionFinished();
    /* If the external camera request is still alive, ends it, stops the Lamborghini camera and
     * starts it again unless ShouldStopFollowCamera says it should stay stopped; otherwise does
     * nothing. */
    void EndMotion();
    /* True when the Lamborghini camera should be stopped: the player has gone, or the player's
     * squared horizontal distance from the world origin is below m_stopDistanceSquared. Once
     * stopped, it stays stopped until that squared distance is above m_stopDistanceSquared and the
     * player stands on the ground (IsPlayerOnGround). */
    bool ShouldStopFollowCamera();
    /* Unless m_updateDisabled is set, advances a playing motion or updates the Lamborghini
     * camera, stopping or restarting it as needed. */
    void Update(float dt);
    /* Plays the camera motion of the file id (an EggLastMechFile::Id), placed at position and
     * turned by rotation (y, then x, then z). When the motion is not found it only stores the null
     * motion: m_finished, the camera mode and the request keep their values. When it is found,
     * CreateCameraModeUser must return a camera mode: only the callbacks depend on the mode, and
     * the request is made either way, where PJSCamera::CreateExternalCameraRequest reads the mode's
     * m_unitIndex unchecked. */
    void PlayMotion(int id, const Vector3 &position, const Angle3 &rotation);

    /* 0x00 */ EggLastMech *m_mech;
    /* 0x04 */ Boss::Camera::Lamborghini *m_camera;
    /* The task's owner slot: the constructor stores the task here through the task's link, and the
     * task clears it when it is destroyed. Only the constructor's non-null allocation path sets
     * it. */
    /* 0x08 */ CameraTask *m_task;
    /* 0x0C */ boost::weak_ptr<PJSCamera::ExternalCameraRequest> m_request;
    /* 0x14 */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraModeUser> m_cameraMode;
    /* 0x1C */ KeyFrameMotion *m_motion;
    /* 0x20 */ float m_frame;
    /* 0x24 */ u8 field_0x24[4];
    /* 0x28 */ Matrix34 m_matrix;
    /* 0x58 */ bool m_finished;
    /* 0x59 */ bool m_stopped;
    /* The constructor clears this flag. No known caller sets it. */
    /* 0x5A */ bool m_updateDisabled;
    /* The squared distance below which the Lamborghini camera stops: 62500 in
     * Stage::BossEggmanRobbo_0615, 90000 in the other stages. */
    /* 0x5C */ float m_stopDistanceSquared;

  private:
    /* Copying is disabled: the camera owns m_camera and is m_task's owner slot. Declared and not
     * defined. */
    EggLastMechCamera(const EggLastMechCamera &);
    EggLastMechCamera &operator=(const EggLastMechCamera &);
};
CHECK_OFFSETOF(EggLastMechCamera, m_request, 0xC);
CHECK_OFFSETOF(EggLastMechCamera, m_motion, 0x1C);
CHECK_OFFSETOF_GC(EggLastMechCamera, m_matrix, 0x28);
CHECK_OFFSETOF_GC(EggLastMechCamera, m_finished, 0x58);
CHECK_OFFSETOF_GC(EggLastMechCamera, m_updateDisabled, 0x5A);
CHECK_OFFSETOF_GC(EggLastMechCamera, m_stopDistanceSquared, 0x5C);
CHECK_SIZEOF_GC(EggLastMechCamera, 0x60);
CHECK_SIZEOF_PS2(EggLastMechCamera, 0x80);

} // namespace EggLastMech

#endif
