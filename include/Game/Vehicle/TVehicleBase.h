#ifndef GAME_VEHICLE_TVEHICLEBASE_H
#define GAME_VEHICLE_TVEHICLEBASE_H

#include "Game/Common/CharInfo.h"
#include "Game/Collision/CharaColliMoveArgs.h"
#include "Game/System/BitSet.h"
#include "Game/Vehicle/VehicleKind.h"
#include "Game/Math/Geometry.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharCommand;
class Task;
struct MaterialParam;

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class CharaColliBase;
} // namespace CharaColli
namespace Collision {
class CollisionResult;
} // namespace Collision
} // namespace System
} // namespace SonicteamUSA

class CharaColliMoveRecord;

namespace Vehicle {

class CharaColliMove;
class VehicleTask;

/* Vehicle::VehicleBaseImpl: the object behind TVehicleBase's m_impl, defined in TVehicleBase.cpp.
 * The class name comes from the type name of the boost::bind object that its constructor makes from
 * one of its member functions. */
class VehicleBaseImpl;

/* The argument of TVehicleBase::OnCollision (name inferred from Player::CollisionEventArgs, the
 * player's counterpart). The sweeps in VehicleCollision.cpp, TVehicleCarMove.cpp and
 * VehicleCharaColli.cpp declare one as a local for each such hit: in the last one its stack
 * word (USA (GUPE8P) 0x80333E1C) lies next to the loop's iterator, above the temporaries of the
 * earlier statements. The result and its detail belong to the sweep's list, which the sweep deletes
 * before it returns, so an override must copy what it needs afterwards. */
struct CollisionEventArgs {
    /* 0x0 */ SonicteamUSA::System::Collision::CollisionResult *result;
};
CHECK_SIZEOF(CollisionEventArgs, 0x4);

/* Vehicle::TVehicleBase (class name from RTTI, with CharInfo as its only base): the base class of
 * the vehicles. The names of its functions and members are inferred, and so are the parameter
 * spellings and the return types of GetSeatTransform and of the virtual functions that only return
 * a constant here.
 *
 * A character gets on in two steps: SetDriver reserves the vehicle for it, and StartDriving follows
 * when it has reached its seat. StopDriving and ReleaseDriver end the ride. The player's behaviour
 * DriveVehicle does this and puts the player on its seat in every frame (GetSeatTransform). The
 * enemies BkNinja and BkSoldier come with a vehicle that has them as its driver from the start. */
class TVehicleBase : public CharInfo {
  public:
    /* Bit numbers in m_vehicleFlags. */
    enum VehicleFlag {
        FLAG_DRIVEN = 0, /* from StartDriving to StopDriving */
        /* A ride has ended. From then on VehicleTask counts the time without a driver. */
        FLAG_WAS_DRIVEN = 2,
        /* VehicleTask removes the vehicle when it has no driver and no camera is near. */
        FLAG_REMOVE_OUT_OF_RANGE = 3,
        FLAG_IGNORE_INPUT = 4 /* see SetInputIgnored */
    };

    explicit TVehicleBase(Kind::Id kind);
    virtual ~TVehicleBase();
    /* Passes the command to OnCommand, through the command unit of the implementation object. */
    virtual void ReceiveCommand(CharCommand *command);
    /* IsPlayerOrNpc, CanGetItem and IsPlayer return what the driver answers, or false when there is
     * none. The other two return false. */
    virtual bool IsPlayerOrNpc();
    virtual bool CanGetItem();
    virtual bool IsPlayerOrNpcCharacter();
    virtual bool IsPlayerCharacter();
    virtual bool IsPlayer();

    /* Moves the vehicle to a place. Most overrides place their models too; GunLift starts its path
     * at the position. */
    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation);
    /* Gives the driver's place: here the vehicle's own position and rotation, in most of the
     * overrides those of a frame of the model. Either pointer may be null. The two batteries write
     * only the yaw of the rotation. */
    virtual void GetSeatTransform(Vector3 *position, Angle3 *rotation);
    /* Called by Start. Empty here. The overrides set the health and create the model and the
     * collision objects. */
    virtual void OnStart();
    /* Handles the commands that the vehicle receives. */
    virtual void OnCommand(CharCommand *command) = 0;
    /* The vehicle has run into something. The sweeps that move a vehicle call it for a hit against
     * which it moves. Empty here. */
    virtual void OnCollision(CollisionEventArgs &args);
    /* VehicleTask calls it with the time of the vehicle's m_frameTime. */
    virtual void Update(float dt) = 0;
    /* The driver has reached its seat: sets FLAG_DRIVEN, resets FLAG_REMOVE_OUT_OF_RANGE and gives
     * the vehicle the user id of m_driver, if there is one. character is not read here, and the
     * overrides only pass it on. DriveVehicle passes the player itself; its SetDriver gets the
     * player's internal option. */
    virtual void StartDriving(const boost::weak_ptr<CharInfo> &character);
    /* The driver gets off: resets FLAG_DRIVEN, sets FLAG_WAS_DRIVEN and FLAG_REMOVE_OUT_OF_RANGE,
     * starts the time without a driver and sets the user id to -1. */
    virtual void StopDriving();
    /* Whether the vehicle has a weapon of its own. The player then has the ability UseVehicleWeapon
     * in place of UseWeapon. */
    virtual bool HasWeapon();
    /* Whether the camera's direction does not count for the stick: the player then has the status
     * InputWithoutCamera. True for the birds, the batteries and the gun lift. */
    virtual bool UsesInputWithoutCamera();
    /* Whether the vehicle can leave its place. SetVehicle gives up its vehicle when this is true
     * and somebody drives it. Only the two batteries return false. */
    virtual bool IsMobile();
    /* Whether the vehicle first blinks and then disappears when nobody has driven it for some time
     * (VehicleTask::Update). True for the cars, the walkers and the air saucer. */
    virtual bool DisappearsWhenIdle();
    /* Whether GetDriverMotionFrame gives the frame of the driver's motion, which then runs with the
     * vehicle's. True for the birds and the walkers. */
    virtual bool ProvidesDriverMotionFrame();
    virtual float GetDriverMotionFrame();
    /* Let the vehicle blink as a sign that it will disappear. Without effect here. */
    virtual void StartBlink();
    virtual void StopBlink();
    virtual bool IsBlinking();
    /* Hide and show the vehicle. Without effect here. */
    virtual void Hide();
    virtual void Show();
    /* The base ignores parameters. Vehicle::AirSaucer's override passes it to
     * WeaponModel::SetMaterialParam with its model and Vehicle::BirdBase::BirdBase's to
     * BirdModelBase::SetMaterialParam of its model, both in r4 as they received it (USA (GUPE8P)
     * 0x801B1364, 0x802CB578), which gives the parameter; it may be null (SetAtomicMaterialParam
     * tests it). */
    virtual void SetMaterialParam(const MaterialParam *parameters);

    /* True when no camera is nearer to the vehicle than range. The second camera counts only while
     * two players play (g_gameState.currentStage.isTwoPlayer). */
    bool IsOutOfCameraRange(float range);
    /* Sends the driver, if there is one, a DeadCommand. */
    void KillDriver();
    /* Sends the driver, if there is one, a Player::StartJumpCommand, with the direction unless it
     * is null. The player gets off with it. */
    void MakeDriverJump(const Vector3 *direction);
    /* GetVelocity, GetRecord, ClearRecord, SetRecord and SetCallback of the vehicle's
     * CharaColliMove. Without one, the first two return zero and null, and the others do
     * nothing. */
    Vector3 GetVelocity() const;
    CharaColliMoveRecord *GetMoveRecord() const;
    void ClearMoveRecord();
    void SetMoveRecord(const CharaColliMoveRecord &record);
    void SetMoveCallback(const CharaColliMoveCallback &callback);
    /* The vehicle's two collision objects. Their names follow the files of the batteries and of the
     * gun lift (BATTERYGUN_COL_RIDE.CCL, BATTERYGUN_COL_HIT.CCL): a character gets on where it
     * touches the first, and attacks hit the second. In the walkers and the air saucer the first is
     * the solid body and the second the volume for getting on; from StartDriving to StopDriving
     * they have only the second, a sphere. The sweeps of a vehicle pass over both. */
    boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> GetRideColli() const;
    boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> GetHitColli() const;
    void ReleaseRideColli();
    void SetRideColli(boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> colli);
    /* resource is the data of a .CCL file (parameter type inferred), here and in CreateHitColli. */
    void CreateRideColli(void *resource);
    void ReleaseHitColli();
    void SetHitColli(boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> colli);
    void CreateHitColli(void *resource);
    /* Sets the health to its maximum. */
    void RestoreHealth();
    float GetHealth();
    void SetHealth(float health);
    /* The sum stays between 0 and the maximum. */
    void AddHealth(float amount);
    float GetMaxHealth();
    void SetMaxHealth(float maxHealth);
    /* Copies m_position and m_rotation. Either pointer may be null. */
    void GetTransform(Vector3 *position, Angle3 *rotation) const;
    /* DriveVehicle sets it in every frame to the player's status IgnoreInput. Only the birds' path
     * flight reads it. */
    bool IsInputIgnored();
    void SetInputIgnored(bool ignored);
    /* The owner of the shots that the vehicle's weapon fires. DriveVehicle passes the player's
     * external option. */
    const boost::weak_ptr<CharInfo> &GetShotOwner() const;
    const boost::weak_ptr<CharInfo> &GetDriver() const;
    void SetShotOwner(const boost::weak_ptr<CharInfo> &owner);
    /* When character is the driver, forgets it and the owner of the shots and points m_frameTime at
     * g_gameState.frameTime.character. The comparison locks both weak pointers, so when both have
     * expired they compare equal (both null) and the reset is done too. */
    void ReleaseDriver(const boost::weak_ptr<CharInfo> &character);
    /* When the vehicle has no driver, makes character its driver, forgets the owner of the shots
     * and returns true; otherwise returns false. The vehicle then runs on the driver's frame time:
     * m_frameTime keeps pointing at it when the driver expires, until ReleaseDriver resets it or a
     * later call replaces it, and VehicleTask::Update reads it in every frame, so it must stay
     * readable until then. */
    bool SetDriver(const boost::weak_ptr<CharInfo> &character);
    /* Passes a command that the vehicle does not handle itself to the driver's ExecuteCommand and
     * marks it as received. A RideCommand, LeaveCommand, CancelBehaviorCommand, LaunchCommand,
     * StreamCommand, StartExternalControlCommand or EndExternalControlCommand is only marked, so
     * that it has no effect on the driver. */
    void ForwardCommandToDriver(CharCommand *command);
    /* Returns the vehicle kind stored in VehicleBaseImpl. */
    Kind::Id GetKind();
    /* Returns a copy of m_self. The game calls a copy that the linker kept from another unit
     * (0x800E8CD4). */
    boost::weak_ptr<TVehicleBase> GetSelf() const {
        return m_self;
    }
    /* Finishes the vehicle's task, which then removes the vehicle. */
    void Finish();
    /* VehicleTask's constructor calls it: stores self, which refers to this vehicle, and calls
     * OnStart. */
    void Start(const boost::weak_ptr<TVehicleBase> &self);

    /* The position at the end of the previous update. The walkers and the air saucer sweep from it
     * to m_position. */
    /* 0x64 */ Vector3 m_previousPosition;
    /* 0x70 */ BitSet32 m_vehicleFlags; /* VehicleFlag */
    /* Each of these tasks stores itself here in its constructor and clears the pointer in its
     * destructor. The first is the vehicle's Vehicle::Effect task, declared as a Task: a
     * Vehicle::Effect declaration here would hide the global Effect namespace from the vehicles
     * that use Effect::System. */
    /* 0x74 */ Task *m_vehicleEffect;
    /* 0x78 */ VehicleTask *m_task;
    /* 0x7C */ CharaColliMove *m_colliMove;
    /* 0x80 */ boost::weak_ptr<CharInfo> m_driver;
    /* 0x88 */ boost::weak_ptr<CharInfo> m_shotOwner;
    /* 0x90 */ boost::weak_ptr<TVehicleBase> m_self;
    /* 0x98 */ boost::scoped_ptr<VehicleBaseImpl> m_impl;
};
CHECK_SIZEOF(Vehicle::TVehicleBase, 0x9C);

} // namespace Vehicle

#endif
