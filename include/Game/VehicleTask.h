#ifndef GAME_VEHICLETASK_H
#define GAME_VEHICLETASK_H

#include "Game/Task.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Vehicle {

class TVehicleBase;

/* Vehicle::VehicleTask (class name from RTTI, with Task as its only base): the task that runs a
 * vehicle. The layout comes from the constructor at 0x801B5DF8; only the constructor and the
 * methods that the SET_VEHICLE gadget and the BkWingLargeAI file call are declared (placeholder
 * names, behaviour inferred from their bodies). */
class VehicleTask : public Task {
  public:
    VehicleTask(Task *parent, const boost::shared_ptr<TVehicleBase> &vehicle);
    virtual ~VehicleTask();
    virtual void Update(float dt);

    /* Returns the vehicle's kind (fn_801B6938 of the vehicle). */
    int fn_801B5B08();
    /* When m_vehicle holds a vehicle, sets bit 3 of the bit flags at its 0x70 (behaviour from its
     * body). */
    void fn_801B5CE8();
    /* Stores value in field_0x30. */
    void fn_801B5D1C(float value);
    /* Passes position and rotation to a virtual function of the vehicle. */
    void fn_801B5D24(const Vector3 *position, const UnkRotation3 *rotation);
    /* Returns the result of another virtual function of the vehicle. */
    bool fn_801B5AA4();
    /* Returns true unless the weak pointer at 0x80 of the vehicle has expired. */
    bool fn_801B5AD4();
    /* Returns a weak pointer to m_vehicle (USA (GUPE8P) 0x8018DF2C, behaviour from its body). */
    boost::weak_ptr<TVehicleBase> fn_8018DF2C() {
        return m_vehicle;
    }

    /* 0x28 */ boost::shared_ptr<TVehicleBase> m_vehicle; /* name inferred */
    /* 0x30 */ float field_0x30;
    /* 0x34 */ u32 field_0x34; /* not seen used; the creator allocates 0x38 bytes */
};
CHECK_SIZEOF(Vehicle::VehicleTask, 0x38);

/* The record that an entry of the vehicle kind table points to (placeholder name): GetName returns
 * its name and fn_801B48D4 creates a vehicle of the kind with create, passing the kind. */
struct VehicleKindInfo {
    /* 0x0 */ const char *name;
    /* 0x4 */ TVehicleBase *(*create)(int kind);
};
CHECK_SIZEOF(Vehicle::VehicleKindInfo, 0x8);

/* Returns the name in the record of a vehicle kind (0 to 13), or an empty string when the kind has
 * no record. The North American Xbox release names the function and its parameter in its check,
 * "Vehicle::GetName() kind is out of range", in Japanese (0x23DEF0, USA (GUPE8P) 0x801B4B34). */
const char *GetName(int kind);

} // namespace Vehicle

/* The records that the vehicle kind table points to, in table order (kinds 5 to 13; placeholder
 * names except g_airBoltKindInfo, which is inferred). The records of kinds 1 to 4 are the
 * m_vehicle members of lbl_8053B948 (TVehicleCar.h). lbl_805E83D8 and lbl_805E83E4 are defined in
 * Walker.cpp, lbl_805E8440 in AirSaucer.cpp, lbl_805E8464 in AirWing.cpp, g_airBoltKindInfo in
 * AirBolt.cpp, and the last four in BatteryArmy.cpp, BatteryBlackKiller.cpp and GunLift.cpp. */
extern Vehicle::VehicleKindInfo lbl_805E83D8;
extern Vehicle::VehicleKindInfo lbl_805E83E4;
extern Vehicle::VehicleKindInfo lbl_805E8440;
extern Vehicle::VehicleKindInfo lbl_805E8464;
extern Vehicle::VehicleKindInfo g_airBoltKindInfo;
extern Vehicle::VehicleKindInfo lbl_805E52AC;
extern Vehicle::VehicleKindInfo lbl_805E52E4;
extern Vehicle::VehicleKindInfo lbl_805ED118;
extern Vehicle::VehicleKindInfo lbl_805ED120;

/* The vehicle kinds are looked up in an eight-byte table (the first word points to the kind's
 * record, the byte at 0x4 is a flag). Vehicle::GetName above reads it as well; the names of the
 * functions below are unknown (placeholder names, behaviour inferred from their bodies). The table
 * has fourteen entries; the functions that take a kind index it directly without a range check, so
 * valid kinds are 0 through 13. */
extern "C" {
/* Sets the kind's flag byte to 1 (behaviour from its body). */
void fn_801B4850(int kind);
/* Calls fn_801C0ADC, then clears the flag bytes of all fourteen kinds. The second hook of the
 * set-object type VehicleDataEnd calls it. */
void fn_801B486C(void);
/* Calls fn_801C0AD4. The first hook of the set-object type VehicleDataStart calls it. */
void fn_801B48B4(void);
/* Returns the kind's flag byte; fn_801B48D4 creates nothing when it is 0. */
bool fn_801B4B5C(int kind);
/* When the kind's flag byte is set and it has a record with a factory, creates a vehicle of the
 * kind with the factory, then allocates a Vehicle::CharaColliMove and a VehicleTask for it, both
 * with the task that TaskManager::GetTaskRoot returns for index 12 as their parent, and returns the
 * task. Each object is constructed only when its allocation succeeds: a failed CharaColliMove
 * allocation skips that object and still allocates the VehicleTask, and a failed VehicleTask
 * allocation returns null. Returns null when the flag is clear or the kind has no record or no
 * factory. */
Vehicle::VehicleTask *fn_801B48D4(int kind);
}

#endif
