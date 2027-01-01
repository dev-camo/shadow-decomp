#ifndef GAME_CAMERA_CAMERAMODELOOKFRONT_H
#define GAME_CAMERA_CAMERAMODELOOKFRONT_H

#include "Game/Camera/PJSCameraMode.h"
#include "Game/Player/Player.h"
#include "Game/Math/Geometry.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace PJSCamera {

class CameraModeLookFront;

/* What CameraModeLookFront keeps besides its parameters: the direction from the player to the point
 * at which the camera looks, and six values that say where it stands and how it turns. The mode's
 * constructor takes them from the first six of CameraModeParam::m_float, in this order (all names
 * inferred). */
struct LookFrontImpl {
    /* 0x801C557C: 200, 25, 5, 120, 60 and 155. m_direction is not set. */
    LookFrontImpl();
    /* Empty. Declared in the class (inferred): boost::checked_delete for this class is called out
     * of line (0x801C50A8, called at 0x801C507C in the scoped pointer's destructor). This
     * compiler keeps checked_delete out of line when its delete calls an inline destructor;
     * without a declared destructor it is expanded into the scoped pointer's destructor
     * (measured). */
    ~LookFrontImpl() {}

    /* 0x801C51D4: turns m_direction towards the player's velocity and gives mode its eye and its
     * look point. */
    void Update(float dt, CameraModeLookFront *mode, boost::shared_ptr<Player::Player> player);
    /* 0x801C5330: turns m_direction towards velocity, by at most maxYaw and maxPitch radians. */
    void TurnTowards(const Vector3 &velocity, float maxYaw, float maxPitch);

    /* The distance of the look point from the player, along m_direction */
    /* 0x00 */ float m_aheadDistance;
    /* The distance of the eye from the point above the player, away from the look point */
    /* 0x04 */ float m_backDistance;
    /* The height of this point, along the player's up direction */
    /* 0x08 */ float m_height;
    /* How fast m_direction turns, in degrees per second */
    /* 0x0C */ float m_yawSpeed;
    /* 0x10 */ float m_pitchSpeed;
    /* The greatest angle in degrees between m_direction and the velocity, seen from above, at which
     * the camera still turns to the side. It does not follow a player who runs towards it. */
    /* 0x14 */ float m_maxYawDifference;
    /* The unit vector from the player towards the look point */
    /* 0x18 */ Vector3 m_direction;
    /* No function that we know accesses this word. */
    /* 0x24 */ u8 field_0x24[0x28 - 0x24];

  private:
    /* Reconstruction safeguards: the native copy and assignment are not recovered. */
    LookFrontImpl(const LookFrontImpl &);
    LookFrontImpl &operator=(const LookFrontImpl &);
};
CHECK_OFFSETOF_GC(LookFrontImpl, m_direction, 0x18);
CHECK_SIZEOF_GC(LookFrontImpl, 0x28);
CHECK_SIZEOF_PS2(LookFrontImpl, 0x40);

/* PJSCamera::CameraModeLookFront (class name from RTTI): a camera that stands behind the player of
 * its camera unit and looks where the player is going. Create allocates 0xB0 bytes. The virtual
 * functions are declared in the order of its vtable (0x8053C120). */
class CameraModeLookFront : public PJSCameraMode {
  public:
    /* 0x801C50D0: takes the view angles and the six values of m_impl from params, unless it is
     * null. */
    CameraModeLookFront(const SonicteamUSA::System::Camera::CameraModeParam *params, int unitIndex);
    /* The create function that PJSCameraFactory registers (name inferred). */
    static SonicteamUSA::System::Camera::CameraMode *
    Create(const SonicteamUSA::System::Camera::CameraModeParam *params, int unitIndex);

    /* Returns Mode::LookFront (0x801C4D60). */
    virtual int GetId();
    /* 0x801C4EEC. Does nothing without a player. */
    virtual void OnUpdate(float dt, SonicteamUSA::System::Camera::CameraRequest *request);
    /* 0x801C4DBC: starts with the direction in which the player moves or, for a player who hardly
     * moves, faces. Without a player it is (0, 0, -1). */
    virtual void OnSwitchOn(SonicteamUSA::System::Camera::CameraRequest *request);
    /* Does nothing (0x801C4DB8). */
    virtual void OnSwitchOff(SonicteamUSA::System::Camera::CameraRequest *request);
    /* 0x801C4FF4. */
    virtual ~CameraModeLookFront();

    /* 0xAC */ boost::scoped_ptr<LookFrontImpl> m_impl;
};
CHECK_OFFSETOF_GC(CameraModeLookFront, m_impl, 0xAC);
CHECK_SIZEOF_GC(CameraModeLookFront, 0xB0);
CHECK_SIZEOF_PS2(CameraModeLookFront, 0xE0);

} // namespace PJSCamera

#endif
