#ifndef GAME_PLAYERBEHAVIORDRIVEVEHICLE_H
#define GAME_PLAYERBEHAVIORDRIVEVEHICLE_H

#include "Game/PlayerBase.h"
#include "Game/PlayerBehavior.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharCommand;

namespace Vehicle {
class TVehicleBase;
}

namespace Player {
namespace Behavior {

/* Player::Behavior::InitializeArgsDriveVehicle (class name from RTTI): the arguments for
 * DriveVehicle, 0x10 bytes. GetOnVehicleCommand builds them. The constructor (0x8009AB80 in USA
 * (GUPE8P)) and the destructor (0x8009AB10) are defined in the class: their only copies are in the
 * file of that command. The member's name is inferred. */
class InitializeArgsDriveVehicle : public InitializeArgs {
  public:
    InitializeArgsDriveVehicle(const boost::weak_ptr<Vehicle::TVehicleBase> &vehicle)
        : InitializeArgs(Type::DriveVehicle), m_vehicle(vehicle) {}
    virtual ~InitializeArgsDriveVehicle() {}

    /* 0x08 */ boost::weak_ptr<Vehicle::TVehicleBase> m_vehicle;
};
CHECK_SIZEOF(InitializeArgsDriveVehicle, 0x10);

/* Player::Behavior::DriveVehicle (class name from RTTI): the player jumps onto a vehicle and drives
 * it, 0x48 bytes. m_mode and m_passedTime have their names from the debug display of the E3 2005
 * prototype (G9SJ8P, 0x80098A0C), which labels them "Mode" and "Passed"; the other names are
 * inferred. */
class DriveVehicle : public Behavior {
  public:
    enum Mode { MODE_BOARDING = 0, MODE_DRIVING };
    enum Flag {
        FLAG_LEAVE = 0,         /* the vehicle does not exist any more */
        FLAG_DRIVING,           /* the vehicle gets the player's input */
        FLAG_FRAME_FROM_VEHICLE /* the vehicle gives the frame of the player's motion */
    };

    DriveVehicle(const boost::shared_ptr<PlayerBase> &player);
    virtual ~DriveVehicle();
    /* args: InitializeArgsDriveVehicle. True when the vehicle exists and has no driver. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* args: InitializeArgsDriveVehicle. Makes the player's internal option the driver of the
     * vehicle and its external option the owner of the vehicle's shots, drops a stick
     * (Weapon::Type::Stick) and plays STATE_SPIN (blend 5.0f) for the jump onto the vehicle. The
     * player has the abilities Jump and UseWeapon, or UseVehicleWeapon instead of the latter when
     * the vehicle has a weapon of its own. Requests Idle when the vehicle does not exist any more
     * or already has a driver. */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Also leaves the vehicle. */
    virtual void Finalize(Type::Id nextId);
    /* Does nothing when the vehicle does not exist any more.
     * - TouchLineCommand (0x111) and TouchHangCommand (0x112): are marked as received, so that they
     *   have no effect.
     * - AccelerateInputCommand (1) and ControlVehicleCommand (0x15): the vehicle gets a copy while
     *   FLAG_DRIVING is set. */
    virtual void OnCommand(CharCommand *command);
    /* Runs the mode and takes the player's velocity from the distance that it has moved. Requests
     * Jump when the vehicle does not exist any more. */
    virtual void Update(float dt);

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* MODE_DRIVING: puts the player on its seat. */
    void UpdateSeat();
    /* Returns the player's place on the vehicle, or its present one when the vehicle does not exist
     * any more. On an AirSaucer (vehicle kind 7) the player stays upright, and while FLAG_DRIVING
     * is set its feet get their places too (PlayerMotion::SetIKTarget). */
    void GetSeatTransform(Vector3 *position, UnkRotation3 *rotation);
    /* Sets FLAG_DRIVING and the status bit InVehicle and lets the vehicle know its driver
     * (fn_801B62C4) and the driver's material parameters. */
    void StartDriving();
    /* Frees the vehicle and the player's feet. */
    void LeaveVehicle();
    /* MODE_BOARDING: moves the player to its seat in an arc within half a second, then plays
     * STATE_IDLE (blend 5.0f) and starts MODE_DRIVING. */
    void UpdateBoarding();

    /* 0x1C */ int m_mode;                   /* Mode */
    /* 0x20 */ UnkBitFlags_80014E04 m_flags; /* Flag */
    /* 0x24 */ float m_passedTime;           /* seconds; starts again when the player sits down */
    /* 0x28 */ Vector3 m_startPos;           /* before the jump onto the vehicle */
    /* 0x34 */ UnkRotation3 m_startRot;
    /* 0x40 */ boost::weak_ptr<Vehicle::TVehicleBase> m_vehicle;
};
CHECK_SIZEOF(DriveVehicle, 0x48);

extern const BehaviorDesc g_driveVehicleBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
