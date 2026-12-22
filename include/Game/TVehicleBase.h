#ifndef GAME_TVEHICLEBASE_H
#define GAME_TVEHICLEBASE_H

#include "Game/CharInfo.h"
#include "Game/CharaColliMoveArgs.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharCommand;
class Task;
struct Unk801A35ACParameters;

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class CharaColliBase;
} // namespace CharaColli
namespace Collision {
struct CollisionResult;
} // namespace Collision
} // namespace System
} // namespace SonicteamUSA

namespace Vehicle {

class CharaColliMove;
class UnkCharaColliMoveRecord_803334A4;
class VehicleTask;

/* Vehicle::VehicleBaseImpl: the 0x2C-byte object that TVehicleBase's constructor allocates and
 * constructs with the vehicle type (0x801B7338) and keeps at 0x98. The class name comes from the
 * type name of the boost::bind object that its constructor makes from one of its member
 * functions; it is defined in TVehicleBase.cpp. */
class VehicleBaseImpl;

/* The argument of TVehicleBase::fn_801B6348 (placeholder name; Player::CollisionEventArgs is the
 * player's counterpart). The sweeps in Game/fn_801BFB70.cpp, Game/TVehicleCarMove.cpp and
 * Game/fn_80333098.cpp declare one as a local for each such hit: in the last one its stack word
 * (USA (GUPE8P) 0x80333E1C) lies next to the loop's iterator, above the temporaries of the
 * earlier statements. The result and its hit belong to the sweep's list, which the sweep deletes
 * before it returns, so an override must copy what it needs afterwards. */
struct UnkHitArgs_801B6348 {
    /* 0x0 */ SonicteamUSA::System::Collision::CollisionResult *m_result;
};
CHECK_SIZEOF(UnkHitArgs_801B6348, 0x4);

/* Vehicle::TVehicleBase (class name from RTTI, with CharInfo as its only base): the 0x9C-byte base
 * class of the vehicles. The layout comes from its constructor (0x801B6C4C) and destructor
 * (0x801B6B50); only the members that the reconstructed vehicles use are named.
 *
 * Its vtable (0x8053B87C) overrides CharInfo's fn_801DC980 and the five bool slots from
 * fn_80078B2C on, and adds twenty slots. The added slots are declared in vtable order and named
 * after TVehicleBase's implementations, except where the behaviour gives an inferred name; two of
 * them are pure. The return types of the slots that return a constant (0, 1 or a float) and of
 * GetPosition are inferred, and so are the parameter spellings. */
class TVehicleBase : public CharInfo {
  public:
    /* Passes 0x33 to CharInfo's constructor and type to the constructor of the object at 0x98,
     * and sets the word at 0x5C to 6 and the word at 0x30 (the rotation order, inferred) to 2. */
    explicit TVehicleBase(int type);
    virtual ~TVehicleBase();
    /* Passes the command to the object at 0x98 (0x801B6B2C). */
    virtual void fn_801DC980(CharCommand *command);
    /* 0x801B6AB8, 0x801B6A44, 0x801B6A3C, 0x801B6A34 and 0x801B69C0: the first two and the last
     * each call their own slot of the character info at 0x80 and return the result, or false when
     * it has expired; the other two return false. */
    virtual bool fn_80078B2C();
    virtual bool fn_80078B34();
    virtual bool fn_80078B3C();
    virtual bool fn_80078B44();
    virtual bool fn_80078B4C();

    /* Stores the position and the rotation in m_position and m_rotation (0x801B663C; name
     * inferred). Vehicle::VehicleTask::fn_801B5D24 passes them on to this slot. */
    virtual void SetPosition(const Vector3 *position, const UnkRotation3 *rotation);
    /* Copies m_position and m_rotation to the non-null arguments (0x801B657C; name inferred). */
    virtual void GetPosition(Vector3 *position, UnkRotation3 *rotation);
    /* Empty here (0x801B634C). fn_801B6958 calls it after storing m_self. */
    virtual void fn_801B634C();
    /* Pure (name inferred). 0x801B6EDC calls it on the vehicle that the object at 0x98 keeps at
     * its 0xC, passing its own second argument; GunLift's implementation handles commands. */
    virtual void OnCommand(CharCommand *command) = 0;
    /* Called by the vehicle's sweeps for a hit that the vehicle moves into. Empty here
     * (0x801B6348). */
    virtual void fn_801B6348(UnkHitArgs_801B6348 &args);
    /* Pure. Vehicle::VehicleTask's update (0x801B5B2C) passes the float that the vehicle's
     * field_0x60 points to (name inferred). */
    virtual void Update(float dt) = 0;
    /* Sets bit 0 and resets bit 3 of field_0x70, then, unless the character info at 0x80 has
     * expired, passes its word at 0x54 to this vehicle's fn_8007A4CC (0x801B62C4).
     * Slot 0x48 takes a weak pointer to the character (const reference inferred). In USA
     * (GUPE8P), fn_8007E124 converts the player's weak pointer at 0x260 to a temporary
     * weak_ptr<CharInfo>, passes its address in r4 at 0x8007E17C and destroys it after
     * the call. The overrides forward it to the base, which uses field_0x80 instead. */
    virtual void fn_801B62C4(const boost::weak_ptr<CharInfo> &character);
    /* Resets bit 0 and sets bits 2 and 3 of field_0x70, clears the float at 0x28 of the object at
     * 0x98 and passes -1 to this vehicle's fn_8007A4CC (0x801B6254). */
    virtual void fn_801B6254();
    virtual bool fn_801B624C();
    virtual bool fn_801B6244();
    virtual bool fn_801B623C();
    virtual bool fn_801B6234();
    virtual bool fn_801B622C();
    virtual float fn_801B6224();
    virtual void fn_801B6220();
    virtual void fn_801B621C();
    virtual bool fn_801B6214();
    virtual void fn_801B6210();
    virtual void fn_801B620C();
    /* The base ignores parameters. Vehicle::AirSaucer's override passes it to fn_8006310C with
     * its model and Vehicle::BirdBase::BirdBase's to fn_802C8F14 of its model, both in r4 as they
     * received it (USA (GUPE8P) 0x801B1364, 0x802CB578), which gives the parameter; it may be
     * null (fn_800381C4 tests it). */
    virtual void fn_801B6208(const Unk801A35ACParameters *parameters);

    /* True unless one of the players (the first, and the second when the global flag at 0xB2 of
     * lbl_8057D6A0 is set) is nearer to the vehicle's position than radius (0x801B5EE4).
     * Vehicle::VehicleTask's update passes its field_0x30. */
    bool fn_801B5EE4(float radius);
    /* Sends a new DeadCommand (with 4) to the character info at 0x80 unless it has expired
     * (0x801B5FA4). */
    void fn_801B5FA4();
    /* Sends a new Player::StartJumpCommand (with 4, and the direction when it is not null) to the
     * character info at 0x80 unless it has expired (0x801B6030). */
    void fn_801B6030(const Vector3 *direction);
    /* Returns fn_80334DA8 of the CharaColliMove at 0x7C, or lbl_805E07A0 when there is none
     * (0x801B6108). */
    Vector3 fn_801B6108() const;
    /* Returns fn_80334DD0 of the CharaColliMove at 0x7C, or null when there is none
     * (0x801B6150). */
    UnkCharaColliMoveRecord_803334A4 *fn_801B6150() const;
    /* Call fn_80334DDC, fn_80334E24 and fn_80335264 of the CharaColliMove at 0x7C when there is
     * one (0x801B6184, 0x801B61B0 and 0x801B61DC). */
    void fn_801B6184();
    void fn_801B61B0(const UnkCharaColliMoveRecord_803334A4 &record);
    void fn_801B61DC(const CharaColliMoveCallback &callback);
    /* Returns a copy of the probe at 0x10 of the object at 0x98 (0x801B6350). */
    boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> fn_801B6350() const;
    /* Returns what fn_801B6F78 returns for the object at 0x98 (0x801B6380): BatteryArmy passes it
     * to fn_800C4374 as the probe whose attack object it sets up (return type inferred from that
     * use). */
    boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> fn_801B6380() const;
    /* Calls fn_801B6E14 on the object at 0x98 (USA 0x801B63B0; requires field_0x98 to be
     * non-null). */
    void fn_801B63B0();
    /* Stores probe at 0x10 of the object at 0x98 (0x801B63D4). */
    void fn_801B63D4(boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> probe);
    /* Passes the resource, with this vehicle, to the object at 0x98 (0x801B641C; the parameter
     * type is inferred). */
    void fn_801B641C(void *resource);
    /* Calls fn_801B6CF0 on the object at 0x98 (USA 0x801B644C; requires field_0x98 to be
     * non-null). */
    void fn_801B644C();
    /* Stores probe at 0x18 of the object at 0x98 (0x801B6470). */
    void fn_801B6470(boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> probe);
    /* The same with fn_801B6D30 of the object at 0x98 in place of fn_801B6E54 (0x801B64B8; the
     * parameter type is inferred). */
    void fn_801B64B8(void *resource);
    /* Copies the float at 0x4 of the object at 0x98 to its 0x8 (0x801B64E8). */
    void fn_801B64E8();
    /* Returns the float at 0x8 of the object at 0x98 (0x801B64F8). */
    float fn_801B64F8();
    /* Stores value at 0x8 of the object at 0x98 (0x801B6504). */
    void fn_801B6504(float value);
    /* Adds value to the float at 0x8 of the object at 0x98 and clamps the sum between 0 and the
     * float at 0x4 (0x801B6510). */
    void fn_801B6510(float value);
    /* Returns the float at 0x4 of the object at 0x98 (0x801B6564). */
    float fn_801B6564();
    /* Stores value at 0x4 of the object at 0x98 (0x801B6570). */
    void fn_801B6570(float value);
    /* Non-virtual copy of m_position and m_rotation (USA 0x801B65DC). Either output pointer may be
     * null (omitted); position and rotation are checked independently and written only when
     * non-null. */
    void fn_801B65DC(Vector3 *position, UnkRotation3 *rotation) const;
    /* Tests bit 4 of field_0x70 (0x801B6684). */
    bool fn_801B6684();
    /* Sets bit 4 of field_0x70 when value is true and resets it otherwise (0x801B66AC). */
    void fn_801B66AC(bool value);
    /* Return the weak pointers at 0x88 and 0x80 (0x801B66EC and 0x801B67C4; the const reference
     * spelling is inferred). */
    const boost::weak_ptr<CharInfo> &fn_801B66EC() const;
    const boost::weak_ptr<CharInfo> &fn_801B67C4() const;
    /* Stores owner in the weak pointer at 0x88 (0x801B66F4). */
    void fn_801B66F4(const boost::weak_ptr<CharInfo> &owner);
    /* When character refers to the same character info as the weak pointer at 0x80, resets both
     * weak pointers and points field_0x60 at the float at 0x20 of lbl_8057D6A0 (0x801B6718). The
     * comparison locks both weak pointers, so when both have expired they compare equal (both
     * null) and the reset is done too. */
    void fn_801B6718(const boost::weak_ptr<CharInfo> &character);
    /* When the weak pointer at 0x80 has expired, stores character in it, resets the one at 0x88,
     * copies the character's field_0x60 unless character has expired too, and returns true;
     * otherwise returns false (0x801B67CC). The vehicle then borrows the rider's float: field_0x60
     * keeps pointing at it when the rider expires, until fn_801B6718 resets it or a later call
     * replaces it, and Vehicle::VehicleTask's update reads it every frame, so the float must stay
     * readable until then. */
    bool fn_801B67CC(const boost::weak_ptr<CharInfo> &character);
    /* Sets bit 1 of the command's flag byte at 0x7 for the command types 0xB, 0xC, 0x101,
     * 0x121, 0x122, 0x12B and 0x12C; then, unless that bit is set, passes the command to
     * fn_801DC97C of the character info at 0x80 when it has not expired and sets the bit
     * (0x801B6860). */
    void fn_801B6860(CharCommand *command);
    /* Returns the vehicle type, the word at 0x0 of the object at 0x98 (0x801B6938). */
    int fn_801B6938();
    /* Returns a copy of m_self (name inferred). The game calls a copy that the linker kept from
     * another unit (0x800E8CD4). */
    boost::weak_ptr<TVehicleBase> GetSelf() const {
        return m_self;
    }
    /* Sets bit 0 of the m_flags of the Vehicle::VehicleTask at 0x78 (0x801B6944). */
    void fn_801B6944();
    /* Clears field_0x70, stores self in m_self and this vehicle at 0xC of the object at 0x98,
     * then calls fn_801B634C (0x801B6958). */
    void fn_801B6958(const boost::weak_ptr<TVehicleBase> &self);

    /* Vehicle::AirSaucer keeps its position from the end of the previous update here and moves
     * from it to m_position. */
    /* 0x64 */ Vector3 field_0x64;
    /* Bit 0 is set by fn_801B62C4 and reset by fn_801B6254. */
    /* 0x70 */ UnkBitFlags_80014E04 field_0x70;
    /* Each of these tasks stores itself here in its constructor; Vehicle::VehicleTask's
     * destructor clears field_0x78. field_0x74 holds the vehicle's Vehicle::Effect task, declared
     * as a Task: a Vehicle::Effect declaration here would hide the global Effect namespace from
     * the vehicles that use Effect::System. */
    /* 0x74 */ Task *field_0x74;
    /* 0x78 */ VehicleTask *field_0x78;
    /* 0x7C */ CharaColliMove *field_0x7C;
    /* 0x80 */ boost::weak_ptr<CharInfo> field_0x80;
    /* Passed as the owner of the shots by GunLift::Update (through fn_801B66EC). */
    /* 0x88 */ boost::weak_ptr<CharInfo> field_0x88;
    /* A weak pointer to this vehicle: Vehicle::VehicleTask's constructor (0x801B5DF8) passes one
     * made from its shared pointer to fn_801B6958, which stores it here (name inferred). */
    /* 0x90 */ boost::weak_ptr<TVehicleBase> m_self;
    /* 0x98 */ boost::scoped_ptr<VehicleBaseImpl> field_0x98;
};
CHECK_SIZEOF(Vehicle::TVehicleBase, 0x9C);

} // namespace Vehicle

#endif
