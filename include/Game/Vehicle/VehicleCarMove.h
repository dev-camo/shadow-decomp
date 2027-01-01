#ifndef GAME_VEHICLE_VEHICLECARMOVE_H
#define GAME_VEHICLE_VEHICLECARMOVE_H

#include "Game/System/BitSet.h"
#include "Game/Common/AttackHitList.h"
#include "Game/Vehicle/CarTypes.h"
#include "Game/Vehicle/VehicleKind.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharCommand;
class CollisionEffect;
struct RpClump;
struct RwFrame;

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class AttackCallbackParam;
class CharaColliBase;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

namespace Vehicle {

class Attack;
class TVehicleCar;
class TVehicleBase;
class TVehicleCamera;

/* The names of the enumerations, of the structs and of their members are inferred. Lengths are in
 * the game's units (a metre is ten of them), times in seconds and angles in radians. */

/* What a car does. The PS2 release (SLUS-21261) stores the state in one byte (0x40BF70). */
enum CarState {
    CAR_STATE_NONE = 0, /* until TVehicleCarMove::Start */
    CAR_STATE_IDLE = 1, /* without a driver */
    CAR_STATE_DRIVEN = 2,
    CAR_STATE_UNUSED_3 =
        3 /* nothing sets it; it would release the camera, as CAR_STATE_IDLE does */
};

/* The motion that the movement asks for the driver, one more than the CarDriverMotion. The PS2
 * release stores it in one byte, too (0x408D54 and 0x408D58). */
enum CarDriverMotionRequest {
    CAR_DRIVER_MOTION_REQUEST_NONE = 0,
    CAR_DRIVER_MOTION_REQUEST_CRUISE = 1,
    CAR_DRIVER_MOTION_REQUEST_CRUISE_BACK = 2,
    CAR_DRIVER_MOTION_REQUEST_CRUISE_LEFT = 3,
    CAR_DRIVER_MOTION_REQUEST_CRUISE_RIGHT = 4,
    CAR_DRIVER_MOTION_REQUEST_DAMAGE = 5,
    CAR_DRIVER_MOTION_REQUEST_IDLE = 6
};

/* A place and a direction. Its constructor, which zeroes the rotation, has an out-of-line copy at
 * USA (GUPE8P) 0x801BF6F4. */
struct CarTransform {
    /* 0x0 */ Vector3 m_position;
    /* 0xC */ Angle3 m_rotation;
};
CHECK_SIZEOF_GC(Vehicle::CarTransform, 0x18);

/* One of the two spheres on which a car moves: the front one stands for both front wheels, the
 * other for both rear ones. The out-of-line copy of its constructor is at USA (GUPE8P)
 * 0x801BF774. */
struct CarWheel {
    /* The bits of m_flags. Each sweep (SweepWheel) sets FLAG_GROUND and FLAG_STEEP anew. */
    enum Flag {
        FLAG_GROUND = 0, /* it touches ground */
        FLAG_BOUNCE = 1, /* SweepWheel passes it on to SweepSphere; nothing sets it */
        FLAG_STEEP = 2   /* it touches something too steep to be ground */
    };

    /* 0x00 */ Vector3 m_position;
    /* 0x0C */ Vector3 m_velocity;
    /* 0x18 */ Vector3 m_groundNormal;
    /* 0x24 */ BitSet32 m_flags;
    /* How far the wheel is out of its rest position, and the same one update before
     * (UpdateSuspension). */
    /* 0x28 */ float m_suspension;
    /* 0x2C */ float m_previousSuspension;
    /* How long it has not touched ground. */
    /* 0x30 */ float m_airTime;
};
CHECK_SIZEOF_GC(Vehicle::CarWheel, 0x34);

/* The state of a drift (UpdateDrift). Its empty constructor has an out-of-line copy at USA (GUPE8P)
 * 0x801BF7BC. */
struct CarDrift {
    /* 0x00 */ float m_time;      /* how long the car has been drifting, 0 when it is not */
    /* 0x04 */ float m_coastTime; /* how long it has been fast without the accelerator */
    /* The time that adds up in a drift while the car is slower than s_slowSpeed, moves backwards or
     * hardly moves sideways; updates in between do not clear it. */
    /* 0x08 */ float m_recoverTime;
    /* The angle by which the models lean forward before a drift. */
    /* 0x0C */ float m_tilt;
    /* 0x10 */ u8 field_0x10;
    /* The body's velocity along its own axes; x is sideways. */
    /* 0x14 */ Vector3 m_localVelocity;
};
CHECK_SIZEOF_GC(Vehicle::CarDrift, 0x20);

/* Where UpdateModels draws the models. The constructor, which zeroes the rotation, has an
 * out-of-line copy at USA (GUPE8P) 0x801BF7A8. */
struct CarModelPose {
    /* Front left, front right, rear left and rear right. */
    /* 0x00 */ float m_tireAngles[4];
    /* 0x10 */ Vector3 m_position;
    /* The body's rotation, which the x and z angles follow with a delay. */
    /* 0x1C */ Angle3 m_rotation;
};
CHECK_SIZEOF_GC(Vehicle::CarModelPose, 0x28);

/* What the driver does (UpdateInput); all zero without a driver. The three amounts approach 1 while
 * their input is given and 0 while it is not. */
struct CarInput {
    /* 0x00 */ float m_steering;          /* follows the stick's x */
    /* 0x04 */ bool m_acceleratorPressed; /* set in the update in which A is pressed */
    /* 0x05 */ bool m_getOff;             /* X is pressed at a speed below s_slowSpeed */
    /* 0x06 */ bool m_accelerator;        /* A is held */
    /* 0x07 */ bool m_reverse;            /* the stick's y is above 0.45 */
    /* 0x08 */ bool m_brake;              /* X is held */
    /* 0x0C */ float m_acceleratorAmount;
    /* 0x10 */ float m_reverseAmount;
    /* 0x14 */ float m_brakeAmount;
};
CHECK_SIZEOF(Vehicle::CarInput, 0x18);

/* The body of a car with its wheels. The out-of-line copy of its constructor is at USA (GUPE8P)
 * 0x801BF70C. */
struct CarBody {
    /* 0x000 */ CarState m_state;
    /* 0x004 */ Vector3 m_position;
    /* 0x010 */ Angle3 m_rotation;
    /* 0x01C */ Vector3 m_up; /* the body's y axis */
    /* 0x028 */ Vector3 m_velocity;
    /* 0x034 */ float m_speed; /* negative while it moves backwards */
    /* 0x038 */ CarDamageLevel m_damageLevel;
    /* The frame that the motions of the damaged models show. */
    /* 0x03C */ float m_motionFrame;
    /* Counts down from 60 updates after damage. While it runs, the models blink (UpdateBlink) and
     * no hit does damage (OnDamage). */
    /* 0x040 */ int m_damageTimer;
    /* The models' pitch from the two suspensions, their lean to the side and their height above the
     * body (UpdateSuspension and MoveWithCollision). */
    /* 0x044 */ float m_suspensionPitch;
    /* 0x048 */ float m_lean;
    /* 0x04C */ float m_suspensionHeight;
    /* The sum of the times that the car has lain on ground that it does not stand on
     * (UpdatePosture); only Reset clears it. */
    /* 0x050 */ float m_overturnedTime;
    /* 0x054 */ CarInput m_input;
    /* 0x06C */ CarDrift m_drift;
    /* 0x08C */ CarModelPose m_model;
    /* 0x0B4 */ CarWheel m_wheels[2]; /* the front one and the rear one */
};
CHECK_SIZEOF_GC(Vehicle::CarBody, 0x11C);

/* What one step of an update leaves for the later ones. Its empty constructor has an out-of-line
 * copy at USA (GUPE8P) 0x801BF708. */
struct CarDriveInfo {
    /* The body's speed and velocity after UpdateDrive. Nothing reads the velocity. */
    /* 0x00 */ float m_speed;
    /* 0x04 */ float m_steeringAngle; /* of the front tires */
    /* 0x08 */ Vector3 m_velocity;
    /* A wheel has come down after at least s_minAirTime in the air. UpdateSound plays the sound and
     * clears it. */
    /* 0x14 */ bool m_landed;
    /* OnHitBefore saves the damage. OnHitAfter subtracts it only for ATTACK_RESULT_DAMAGED. */
    /* 0x18 */ int m_hitDamage;
    /* OnHitAfter clears this only for ATTACK_RESULT_DAMAGED. The E3 2005 prototype (G9SJ8P)
     * returns this flag at 0x80213494. If set, the branch at 0x8021399C skips recording the
     * contact. Retail keeps the writes. No reader is known there. The name is inferred. */
    /* 0x1C */ bool m_skipContactRecord;
};
CHECK_SIZEOF_GC(Vehicle::CarDriveInfo, 0x20);

/* The rest of what the car keeps from one update to the next. Its empty constructor has an
 * out-of-line copy at USA (GUPE8P) 0x801BF6F0. */
struct CarUpdateInfo {
    /* 0x00 */ Vector3 m_cameraPosition; /* m_camera follows it */
    /* Set when a drift ends, until the car hardly moves sideways any more. */
    /* 0x0C */ bool m_isSliding;
    /* Set when a ride starts, until the driver accelerates or reverses; the starting sound plays
     * for as long. */
    /* 0x0D */ bool m_isStarting;
    /* Whether EndUpdate has found ground below a corner of the body, and the last place where it
     * did. */
    /* 0x0E */ bool m_cornerHit;
    /* 0x10 */ Vector3 m_cornerPoint;
};
CHECK_SIZEOF_GC(Vehicle::CarUpdateInfo, 0x1C);

/* Vehicle::TVehicleCarMove (class name from the type names of the shared pointer that
 * Vehicle::TVehicleCar keeps it in, USA (GUPE8P) 0x804CE1A4 and 0x804CE238): moves a car for as
 * long as it lives. The names of its functions and members are inferred unless noted.
 *
 * An update keeps the body of the one before (BeginUpdate), reads the pad while the car is driven
 * (UpdateInput), accelerates and moves the two wheels (UpdateDrive), stops them where they touch
 * something and puts the body between them (MoveWithCollision), and finds the damage level
 * (EndUpdate). UpdateModels then places the models. */
class TVehicleCarMove {
  public:
    TVehicleCarMove(TVehicleCar *car, CarType type);
    ~TVehicleCarMove();

    /* CAR_TYPE_JEEP for any other kind. */
    static CarType GetCarType(Kind::Id kind);
    /* Empty; the car kinds' first hooks call it with their kind. */
    static void Initialize(Kind::Id kind);

    /* Puts an undamaged car at rest at position with rotation. Either may be null: the car then
     * keeps its own. */
    void Reset(const Vector3 *position, const Angle3 *rotation);
    /* The car passes every command here before its own handling. */
    void OnCommand(CharCommand *command);
    void UpdateModels();
    void Update(float dt);
    /* Does nothing when the car is in this state already. For CAR_STATE_DRIVEN it takes the pad of
     * the given user, creates the camera and arms the attack; CAR_STATE_IDLE and CAR_STATE_UNUSED_3
     * release the camera. */
    void ChangeState(CarState state, int user);
    /* The car's first update calls it once. */
    void Start();

    /* The place of the driver's seat. The out-of-line copy is at USA (GUPE8P) 0x801B92D8. */
    const CarTransform *GetSeatTransform() const {
        return &m_seat;
    }

  private:
    /* Finds the first obstacle along the segment. *surfaceKind is the kind of ground that
     * CollisionEffect::PlayContinuous takes.
     *
     * The segment is passed by value (inferred from the one caller): EndUpdate copy-constructs the
     * argument from its named segment (USA (GUPE8P) 0x801BB318). A pointer to a copy-initialised
     * local gives other stack slots for the temporary and the copy. Returns whether FindNearestHit
     * returned a result; *point and *surfaceKind are written only when the result has a detail, and
     * the caller reads *surfaceKind whenever this returns true. Every result that FindNearestHit
     * returns for COLLISION_QUERY_ALL has one. For the land, FindNearestHitInWorld (called at
     * 0x80021EE0) allocates the detail at 0x80021874 and the result's constructor at 0x800218AC
     * stores it. For the objects, CharaColliManager::FindNearestHit is called with withDetail set
     * (0x80021F80), which selects the branch that allocates the detail (0x800C5C1C) before the
     * result's constructor stores it (0x800C53F0). Nothing later writes m_detail (what
     * RunAttackCallbacks calls only reads it). The one exception is CollisionDetail's operator new
     * (0x8001FC88) returning null when its fallback allocator fails; the original does not handle
     * that case either, since operator new stores to the block's words at 0x0 and 0x4 even when the
     * block is null. */
    bool FindGround(Sonicteam::System::Geometry::Line segment, Vector3 *point, u32 *surfaceKind);
    /* Whether the wheel touches ground that is not steeper than CarMoveParams::maxSlope, seen from
     * the body's up vector. A car on its side touches ground without being on it. */
    bool IsWheelOnGround(const CarBody *body, const CarWheel *wheel);
    /* Moves a sphere of the given radius from position along movement (SweepSphere) and stores what
     * it touches in flags, *ground and *hitPoint. *ground is *defaultGround, or straight up when
     * that is null, unless there is ground. */
    bool SweepWheel(Vector3 *hitPoint, Vector3 *ground, TVehicleBase *vehicle, Vector3 *position,
                    Vector3 *movement, BitSet32 *flags, float radius, const Vector3 *defaultGround);
    /* Moves position to the wheel's position as far as the world allows it, and takes the part of
     * the wheel's velocity away that the world stops. */
    void MoveWheel(float dt, CarWheel *wheel, Vector3 *position);
    void MakeDriverGetOff();
    /* Creates the car's hit box. The arguments scale the half extents. */
    void CreateHitBox(int flags, int group, float scaleX, float scaleY, float scaleZ);
    /* Puts the wheels where the body's position and rotation want them. */
    void UpdateWheelPositions();
    /* Creates the ride box, the attack and the hit box of a car without a driver. */
    void SetupColli();
    void CreateCornerEffects();
    void ReleaseAttack();
    /* Clears the attack's damage callback and releases its collision object. Matching workaround:
     * an inferred inline member (name inferred), of which no copy is known. Three functions make
     * the two calls one after the other (USA (GUPE8P) 0x801BA5DC, 0x801BC440 and 0x801BF500), and
     * one of them, the short ReleaseAttack, stays a call in the destructor (0x801BF59C), which the
     * compiler does only to a function that contains a call that could be expanded as well. It is a
     * member of this class and not of the attack's: the North American Xbox release loads the
     * attack's pointer for each of the two calls (0x242DBE and 0x242DD1). Revisit when a release
     * with a copy turns up. */
    void StopAttack();
    /* Lower and raise the drift's tilt by CarMoveParams::driftTiltSpeed: down to 0 and up to
     * CarMoveParams::driftTilt.
     *
     * Matching workaround: two inferred inline members (names inferred), of which no copy is known.
     * UpdateDrift has them expanded: at each of the three places it loads m_carType and forms the
     * record's address again although it has that address in a register (USA (GUPE8P) 0x801BD5F4,
     * 0x801BD6B8 and 0x801BD770). The PS2 release (0x40A180, 0x40A00C and 0x40A0D4) and the North
     * American Xbox release (0x243ED6, and 0x243F7B for the other two) do so too. Written out with
     * param, UpdateDrift has 154 words instead of 169, and with s_params[m_carType] it has 172.
     * With a second pointer to the record at each place 12 words differ. The code is the same only
     * when each place reads the body as m_bodies[0] as well, although body points to it: the start
     * of a function of its own, written out three times. Revisit when a release with copies turns
     * up. */
    void LowerTilt(float dt);
    void RaiseTilt(float dt);
    void EndUpdate();
    /* Shows or hides the brake lights of the model in use. */
    void SetBrakeLights(bool on) const;
    /* The part's frame in its model, or null. */
    RwFrame *GetPartFrame(CarPart part) const;
    /* The clump of the model that the part belongs to. In the North American Xbox release it is a
     * function of its own (0x241770), which SetBrakeLights and GetPartFrame call. Here both have it
     * expanded. GetPartFrame stays a call in SetBrakeLights (USA (GUPE8P) 0x801BA690), because it
     * contains a call that could be expanded as well. */
    RpClump *GetPartClump(CarPart part) const;
    /* The angle of the front tires: the faster the car, the smaller. */
    float GetSteeringAngle();
    /* The acceleration that the accelerator, the reverse gear and gravity give to the wheel. The
     * matrix is the rotation that the wheel drives along. It also takes the sideways part of the
     * wheel's velocity away, unless the car slides or the wheel touches something steep. */
    Vector3 GetWheelAcceleration(CarWheel *wheel, const Matrix34 *matrix);
    void UpdateDrift(float dt);
    /* Move the wheel for dt with the drag that the ground and the brake give, while the car drifts
     * and otherwise. side is the body's x axis. */
    void IntegrateDriftingWheel(float dt, CarWheel *wheel, const Vector3 *acceleration,
                                const Vector3 *side);
    void IntegrateWheel(float dt, CarWheel *wheel, const Vector3 *acceleration,
                        const Vector3 *side);
    /* The damage that the car does at its present speed: none without a driver. */
    int GetHitDamage() const;
    void UpdateSuspension();
    void ClipWheelMotion(Sonicteam::System::Geometry::Sphere *sphere, Vector3 *motion,
                         const Sonicteam::System::Geometry::Sphere *other);
    /* Hides and shows the model in turn while m_damageTimer runs. */
    void UpdateBlink(RpClump *clump);
    void BeginUpdate();
    /* Updates the suspension and destroys the car when the times that it has lain on its side add
     * up to s_overturnedTimeLimit. */
    void UpdatePosture(float dt);
    void MoveWithCollision(float dt);
    /* Kills the driver when the car has gone through a deadly surface since the last update. */
    void CheckDeadSurface();
    void UpdateMotions(float dt);
    void UpdateDrive(float dt);
    void UpdateInput(float dt);
    void UpdateSound();

    /* The callbacks that ChangeState passes to m_vehicleAttack. */
    void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

  public:
    /* The number of updates since Reset; EndUpdate compares it signed. */
    /* 0x000 */ int m_updateCount;
    /* This update's and the one's before. */
    /* 0x004 */ CarBody m_bodies[2];
    /* 0x23C */ CarDriveInfo m_drive;
    /* The index of the parameter record, too. */
    /* 0x25C */ CarType m_carType;
    /* The driver's pad (GamePeripheral::m_userPads). */
    /* 0x260 */ u32 m_pad;
    /* 0x264 */ TVehicleCar *m_car;
    /* While the car is driven. */
    /* 0x268 */ boost::shared_ptr<TVehicleCamera> m_camera;
    /* The collision objects that TVehicleBase::SetRideColli and SetHitColli get. */
    /* 0x270 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_rideColli;
    /* 0x278 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_hitColli;
    /* Owned: ReleaseAttack deletes it. */
    /* 0x280 */ Attack *m_vehicleAttack;
    /* 0x284 */ CarTransform m_seat;
    /* What the driver should play, and what UpdateMotions sent last. */
    /* 0x29C */ CarDriverMotionRequest m_driverMotionRequest;
    /* 0x2A0 */ CarDriverMotionRequest m_driverMotion;
    /* Counts down from 60 updates while the driver plays the damage motion; no other motion is sent
     * then. */
    /* 0x2A4 */ int m_damageMotionTimer;
    /* 0x2A8 */ CarUpdateInfo m_info;
    /* One for each corner of the body (EndUpdate); the bike uses the first two. */
    /* 0x2C4 */ boost::shared_ptr<CollisionEffect> m_cornerEffects[4];
    /* 0x2E4 */ AttackHitList m_hitList;

  private:
    /* Reconstruction safeguard: this object must not be copied. */
    TVehicleCarMove(const TVehicleCarMove &);
    TVehicleCarMove &operator=(const TVehicleCarMove &);
};
CHECK_OFFSETOF_GC(Vehicle::TVehicleCarMove, m_hitList, 0x2E4);
CHECK_SIZEOF_GC(Vehicle::TVehicleCarMove, 0x2F0);
CHECK_SIZEOF_PS2(Vehicle::TVehicleCarMove, 0x3E0);

} // namespace Vehicle

#endif
