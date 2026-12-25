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

/* InitializeArgs payload for DriveVehicle (id 0x1B). No RTTI string is emitted in DriveVehicle
 * because it casts args with static_cast; class and member names and layout inferred from
 * DriveVehicle::fn_802EB530 and Initialize. */
class InitializeArgsDriveVehicle : public InitializeArgs {
  public:
    InitializeArgsDriveVehicle(const boost::weak_ptr<Vehicle::TVehicleBase> &vehicle)
        : InitializeArgs(0x1B), m_vehicle(vehicle) {}
    virtual ~InitializeArgsDriveVehicle() {}

    /* 0x08 */ boost::weak_ptr<Vehicle::TVehicleBase> m_vehicle;
};
CHECK_SIZEOF(InitializeArgsDriveVehicle, 0x10);

/* Player::Behavior::DriveVehicle (class name from RTTI, with Player::Behavior::Behavior as its
 * base): the DriveVehicle behaviour with id 0x1B (0x48 bytes). Parameter, helper and private
 * member names are inferred. */
class DriveVehicle : public Behavior {
  public:
    /* Leaves m_state, m_timer and m_startPos uninitialized; Initialize() must run before
     * Update(). */
    DriveVehicle(const boost::shared_ptr<PlayerBase> &player);
    virtual ~DriveVehicle();
    /* Returns true when the vehicle in args (static_cast to InitializeArgsDriveVehicle, unchecked)
     * is live and its rider weak pointer (fn_801B67C4) has expired. */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Enters DriveVehicle from args (static_cast to InitializeArgsDriveVehicle, unchecked): locks
     * the vehicle, registers player option 0 and 1, stows category-5 weapon, sets driving flags
     * and motion 0xC, records start position/rotation, and updates the HUD vehicle meter. m_player
     * and referenced sub-tasks must be non-null (unchecked). */
    virtual void Initialize(int previousId, const InitializeArgs &args);
    /* Exits DriveVehicle: clears driving flags, enables motion update, releases the vehicle via
     * fn_8007DDA4, and clears the vehicle kind of the player's ActionButtons. m_player and what
     * StageStatus::GetPlayer returns for m_player->field_0x54 must be non-null (unchecked). */
    virtual void fn_802EB454(int nextId);
    /* Does nothing once m_vehicle has expired. Otherwise forwards command 0x1
     * (AccelerateInputCommand, marked as received only when forwarded) and 0x15
     * (ControlVehicleCommand, always marked as received) to the vehicle when m_flags bit 1 is set,
     * and marks commands 0x111 and 0x112 as received. command must be non-null (unchecked). */
    virtual void fn_80072420(CharCommand *command);
    /* Advances boarding interpolation (state 0) or seat tracking (state 1), updates HUD meter and
     * vehicle flags, recomputes player velocity when dt is non-zero, and exits via Jump when
     * m_flags bit 0 is set. m_player and referenced sub-tasks must be non-null (unchecked). */
    virtual void Update(float dt);

    /* Allocates a DriveVehicle for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    /* Empty callback stored in the second slot of DriveVehicle's behaviour record
     * (lbl_804AFB60). */
    static void fn_8007DC14(const boost::shared_ptr<PlayerBase> &player);

  private:
    void fn_8007E51C();
    void fn_8007E28C(Vector3 *outPos, UnkRotation3 *outRot);
    void fn_8007E124();
    void fn_8007DDA4();
    void fn_8007DC60();

    /* 0x1C */ int m_state;
    /* 0x20 */ UnkBitFlags_80014E04 m_flags;
    /* 0x24 */ float m_timer;
    /* 0x28 */ Vector3 m_startPos;
    /* 0x34 */ UnkRotation3 m_startRot;
    /* 0x40 */ boost::weak_ptr<Vehicle::TVehicleBase> m_vehicle;
};
CHECK_SIZEOF(DriveVehicle, 0x48);

} // namespace Behavior
} // namespace Player

/* Behaviour table record for DriveVehicle (USA (GUPE8P) 0x804AFB60). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804AFB60;

#endif
