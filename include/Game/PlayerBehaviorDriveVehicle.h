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

/* InitializeArgs payload for DriveVehicle. No RTTI string is emitted in DriveVehicle because it
 * casts args with static_cast; class and member names and layout inferred from
 * DriveVehicle::CanInitialize and Initialize. */
class InitializeArgsDriveVehicle : public InitializeArgs {
  public:
    InitializeArgsDriveVehicle(const boost::weak_ptr<Vehicle::TVehicleBase> &vehicle)
        : InitializeArgs(Type::DriveVehicle), m_vehicle(vehicle) {}
    virtual ~InitializeArgsDriveVehicle() {}

    /* 0x08 */ boost::weak_ptr<Vehicle::TVehicleBase> m_vehicle;
};
CHECK_SIZEOF(InitializeArgsDriveVehicle, 0x10);

/* Player::Behavior::DriveVehicle (class name from RTTI, with Player::Behavior::Behavior as its
 * base): the DriveVehicle behaviour (0x48 bytes). m_mode and m_passedTime have their names from the
 * debug display of the E3 2005 prototype (G9SJ8P, 0x80098A0C), which labels them "Mode" and
 * "Passed"; the other names are inferred. */
class DriveVehicle : public Behavior {
  public:
    /* Leaves m_mode, m_passedTime and m_startPos uninitialized; Initialize() must run before
     * Update(). */
    DriveVehicle(const boost::shared_ptr<PlayerBase> &player);
    virtual ~DriveVehicle();
    /* Returns true when the vehicle in args (static_cast to InitializeArgsDriveVehicle, unchecked)
     * is live and its rider weak pointer (fn_801B67C4) has expired. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Enters DriveVehicle from args (static_cast to InitializeArgsDriveVehicle, unchecked): locks
     * the vehicle, registers player option 0 and 1, stows category-5 weapon, sets driving flags and
     * STATE_SPIN, records start position/rotation, and updates the HUD vehicle meter. m_player and
     * referenced sub-tasks must be non-null (unchecked). */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Exits DriveVehicle: clears driving flags, enables motion update, releases the vehicle via
     * fn_8007DDA4, and clears the vehicle kind of the player's ActionButtons. m_player and what
     * StageStatus::GetPlayer returns for m_player->field_0x54 must be non-null (unchecked). */
    virtual void Finalize(Type::Id nextId);
    /* Does nothing once m_vehicle has expired. Otherwise forwards command 0x1
     * (AccelerateInputCommand, marked as received only when forwarded) and 0x15
     * (ControlVehicleCommand, always marked as received) to the vehicle when m_flags bit 1 is set,
     * and marks commands 0x111 and 0x112 as received. command must be non-null (unchecked). */
    virtual void OnCommand(CharCommand *command);
    /* Advances boarding interpolation (state 0) or seat tracking (state 1), updates HUD meter and
     * vehicle flags, recomputes player velocity when dt is non-zero, and exits via Jump when
     * m_flags bit 0 is set. m_player and referenced sub-tasks must be non-null (unchecked). */
    virtual void Update(float dt);

    /* Allocates a DriveVehicle for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    void fn_8007E51C();
    void fn_8007E28C(Vector3 *outPos, UnkRotation3 *outRot);
    void fn_8007E124();
    void fn_8007DDA4();
    void fn_8007DC60();

    /* 0x1C */ int m_mode;
    /* 0x20 */ UnkBitFlags_80014E04 m_flags;
    /* 0x24 */ float m_passedTime;
    /* 0x28 */ Vector3 m_startPos;
    /* 0x34 */ UnkRotation3 m_startRot;
    /* 0x40 */ boost::weak_ptr<Vehicle::TVehicleBase> m_vehicle;
};
CHECK_SIZEOF(DriveVehicle, 0x48);

extern const BehaviorDesc g_driveVehicleBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
