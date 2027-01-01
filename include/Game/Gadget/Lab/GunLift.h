#ifndef GAME_GADGET_LAB_GUNLIFT_H
#define GAME_GADGET_LAB_GUNLIFT_H

#include "Game/Camera/CameraModeUser.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Camera/ExternalCameraRequest.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Path/PathCtrl.h"
#include "Game/Vehicle/VehicleBase.h"
#include "Game/System/BitSet.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Vehicle {

/* The speeds of a type of gun lift, as pointers to four float constants (names inferred from
 * GunLift::Update). Update changes the speed only while the lift has a driver (FLAG_DRIVEN) and
 * m_path.IsValid() returns true. Then, while GunLift::FLAG_ACCELERATING is set in m_liftFlags, the
 * speed rises by acceleration per second up to maxSpeed; otherwise a speed above cruiseSpeed falls
 * by acceleration per second down to cruiseSpeed, and any other speed rises by cruiseAcceleration
 * per second up to cruiseSpeed. */
struct GunLiftSpeeds {
    /* 0x0 */ const float *maxSpeed;
    /* 0x4 */ const float *acceleration;
    /* 0x8 */ const float *cruiseSpeed;
    /* 0xC */ const float *cruiseAcceleration;
};
CHECK_SIZEOF(Vehicle::GunLiftSpeeds, 0x10);

/* Vehicle::GunLift (class name from RTTI, with CharInfo and Vehicle::TVehicleBase as its bases):
 * the vehicle of the kinds "GunLiftExpress" and "GunLiftLocal" (see m_type), which differ only in
 * their speeds. While it is driven (FLAG_DRIVEN), Update moves it along the path that SetUpPath
 * found and handles the gun. It is built from the parts 0, 1 and 2 of the GUNLIFT.BIN model:
 * UpdateMatrices places part 1 at frame 1 of part 0, turned about y by m_turretYaw, and part 2 at
 * frame 2 of part 1, tilted about x by m_gunPitch; the names lift, turret and gun are inferred from
 * that placement. The frame lookup (GadgetUtility::GetPartFrameMatrix) leaves its matrix unchanged
 * when the part, the frame or the frame's matrix is missing: the turret is then placed from the
 * identity matrix it starts from, and the gun from whatever m_gunMatrix holds: the previous
 * update's result, or, on the first update, contents the constructor never set (SetVehicle can call
 * SetTransform right after creating the vehicle). Behaviour inferred; method names marked "(name
 * inferred)" and the pointer and reference spellings of the parameters are not original. */
class GunLift : public TVehicleBase {
  public:
    /* Bit indices in m_liftFlags (names inferred from OnCommand, Update, StartDriving, and
     * StopDriving). */
    enum LiftFlag {
        FLAG_FIRING = 0,
        FLAG_ACCELERATING = 2,
        FLAG_MOVE_SOUND_PLAYING = 3,
        FLAG_GUN_MOTION_ACTIVE = 4
    };

    /* Named after the names in the lifts' descriptions, "GunLiftExpress" and "GunLiftLocal". */
    enum Type { TYPE_EXPRESS = 0, TYPE_LOCAL = 1 };

    GunLift(Type type, Kind::Id vehicleKind);
    virtual ~GunLift();

    /* Sets up m_path at position (rotation is not used) and places the parts with
     * UpdateMatrices(0.0f). */
    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation);
    /* Copies the translation and the angles (GetRotYXZ) of frame 10 of part 1 of the turret model
     * to the non-null arguments. The matrix starts as the identity, and
     * GadgetUtility::GetPartFrameMatrix leaves it so when the part, the frame or the frame's matrix
     * is missing; the identity's translation and angles are then copied. */
    virtual void GetSeatTransform(Vector3 *position, Angle3 *rotation);
    /* Clears the angles, the speed, the shot timer and the lift flags, passes 1.0f to SetHealth,
     * builds the character infos and models of the three parts (the turret model is attached to the
     * vehicle itself (GetSelf), not to m_turretInfo), passes the collision data of
     * A20504GUNLIFT_RIDE.CCL to CreateRideColli, gives the turret's and the gun's attack objects
     * OnDamage and sets their m_damageEnabled to false (each only when its attack object locks),
     * creates the lift's and the turret's particle controls and m_camera with OnCameraUpdate. */
    virtual void OnStart();
    /* An AccelerateInputCommand turns the turret and tilts the gun, which is kept between -10 and
     * 60 degrees. A ControlVehicleCommand changes the lift flags (see m_liftFlags), or calls
     * SendStartJump (CONTROL_GET_OFF and CONTROL_ACTION_PRESSED). These commands are marked as
     * received, except those of the jump button. */
    virtual void OnCommand(CharCommand *command);
    virtual void Update(float dt);
    /* After TVehicleBase's: clears m_gunPitch and m_speed, sets m_damageEnabled of the turret's and
     * the gun's attack objects to true (each only when its collision object and then its attack
     * object lock), requests the camera (PJSCamera::CreateExternalCameraRequest), calls the gun
     * model's RequestMotion(2, 1) and sets FLAG_GUN_MOTION_ACTIVE in m_liftFlags whatever the
     * result, creates m_gunParticleCtrl and m_effect and passes SE_Z6055_GUNLIFT3 to
     * AudioManager::Play. */
    virtual void StartDriving(const boost::weak_ptr<CharInfo> &character);
    /* After TVehicleBase's: clears ELEMENT_ACTIVE of m_effect when it locks, releases m_effect and
     * m_gunParticleCtrl, passes 2 to the gun model's ReleaseMotion, sets m_damageEnabled of the
     * attack objects to false (each only when its collision object and then its attack object
     * lock), clears m_gunPitch and m_speed, releases the camera request, stops both sounds and ends
     * m_shotVibration. */
    virtual void StopDriving();
    /* Return true (false in TVehicleBase). */
    virtual bool HasWeapon();
    virtual bool UsesInputWithoutCamera();

    /* Allocate a gun lift of the type for the vehicle kind and construct it when the allocation
     * succeeds (names inferred). */
    static TVehicleBase *CreateExpress(Kind::Id vehicleKind);
    static TVehicleBase *CreateLocal(Kind::Id vehicleKind);
    /* The hooks of the descriptor named "GunLift". The North American Xbox release prints both
     * names for each of the two types (0x223400 and 0x2233C0); that they are members of this class
     * is inferred. */
    static void Finalize();
    static void Initialize();

    /* The damage callback of the turret's and the gun's attack objects (name inferred): blocks the
     * attack, or, while the lift is driven, gives it ATTACK_RESULT_DAMAGED; in that case it also
     * sends the driver, if there is one, a new DamageCommand (null when the allocation fails) and
     * passes 501 to m_turretParticleCtrl's Play. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The update callback of m_camera (name inferred). */
    void OnCameraUpdate(CameraUpdateEventArgs &args);
    /* Places the three parts and their character infos (name inferred). */
    void UpdateMatrices(float dt);
    /* Sets up m_path at position (name inferred). */
    void SetUpPath(const Vector3 *position);
    /* Sends the driver, if there is one, a new Player::StartJumpCommand (null when the allocation
     * fails; name inferred). */
    void SendStartJump();

    /* 0x09C */ Type m_type;
    /* 0x0A0 */ const GunLiftSpeeds *m_speeds;
    /* 0x0A4 */ SonicteamUSA::System::PathCtrl m_path;
    /* 0x0FC */ boost::shared_ptr<GadgetCharInfo> m_liftInfo;
    /* 0x104 */ boost::shared_ptr<GadgetCharInfo> m_turretInfo;
    /* 0x10C */ boost::shared_ptr<GadgetCharInfo> m_gunInfo;
    /* 0x114 */ boost::shared_ptr<GadgetModelInfo> m_liftModel;
    /* 0x11C */ boost::shared_ptr<GadgetModelInfo> m_turretModel;
    /* 0x124 */ boost::shared_ptr<GadgetModelInfo> m_gunModel;
    /* 0x12C */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_liftParticleCtrl;
    /* 0x134 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_turretParticleCtrl;
    /* Created by StartDriving for the gun and reset by StopDriving. */
    /* 0x13C */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_gunParticleCtrl;
    /* The COMMON_EFFECT_CURSOR_GUN that StartDriving creates at m_position. While the lift is
     * driven and the effect locks, Update shows it where a bullet of the gun would hit something
     * (Weapon::Bullet::EstimateHit), or hides it when the bullet would hit nothing. */
    /* 0x144 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x14C */ boost::weak_ptr<PJSCamera::ExternalCameraRequest> m_cameraRequest;
    /* 0x154 */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraModeUser> m_camera;
    /* OnStart clears every bit. FLAG_FIRING: set while the attack button is held, reset by
     * StopDriving too; Update shoots only while it is set. FLAG_ACCELERATING: set while the jump
     * button is held; Update then raises the speed towards maxSpeed (see GunLiftSpeeds for when
     * Update changes the speed). FLAG_MOVE_SOUND_PLAYING: set, starting m_moveSound, on an update
     * in which AdvanceAlongPath returns false, which a step of zero distance (zero speed or dt) on
     * a segment of non-zero length also gives, so it does not prove that the lift moved; reset when
     * AdvanceAlongPath returns true and by StopDriving. FLAG_GUN_MOTION_ACTIVE: set by StartDriving
     * after it requests the motion of the gun's entry 2; reset by StopDriving, and by Update when
     * the gun's motion work locks and bit 0x400000 of its motion player 0's flags
     * (stMtnControlWorkFlag flag 3) is set, which the motion player also sets when a looping motion
     * wraps. Names of the members below inferred from these uses. */
    /* 0x15C */ BitSet32 m_liftFlags;
    /* 0x160 */ float m_gunPitch;
    /* 0x164 */ float m_turretYaw;
    /* 0x168 */ float m_speed;
    /* 0x16C */ float m_shotTimer;
    /* The world matrix of the gun. */
    /* 0x170 */ Matrix34 m_gunMatrix;
    /* 0x1A0 */ AudioLoopHandle m_moveSound;
    /* 0x1BC */ AudioLoopHandle m_accelerateSound;
    /* Started at each shot, after the previous one has been stopped. */
    /* 0x1D8 */ boost::weak_ptr<Vibration::RequestHandle> m_shotVibration;
};
CHECK_SIZEOF_GC(Vehicle::GunLift, 0x1E0);
CHECK_SIZEOF_PS2(Vehicle::GunLift, 0x250);

} // namespace Vehicle

#endif
