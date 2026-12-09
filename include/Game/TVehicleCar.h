#ifndef GAME_TVEHICLECAR_H
#define GAME_TVEHICLECAR_H

#include "Game/GadgetTypeInfo.h"
#include "Game/TVehicleBase.h"
#include "Game/VehicleTask.h"
#include "Game/fn_801B982C.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharCommand;
class Unk80015A7C;
struct RpClump;
struct RpWorld;
struct _stMtnPlayWork;

namespace Vehicle {

class TVehicleCarMove;

/* One model of a car type (placeholder name; the field names are inferred from the loaders in
 * Game/TVehicleCar.cpp). The indices are those of resource key 3 (fn_8001277C), and each one that
 * is not negative is added to the resource list when the type is initialised. The fields are
 * s32 (long), not int (type inferred from the code): the loaders test m_model and m_motion, then
 * read them again where they use them as int or u32 (USA (GUPE8P) 0x801B8D5C and 0x801B8DF4).
 * This compiler reads a long field again for such a conversion but would reuse a tested int. */
struct VehicleCarModelData {
    /* The resource index of the clump, or -1 for none. */
    /* 0x00 */ s32 m_model;
    /* The entry of lbl_8051D208 whose world the clump is put in. */
    /* 0x04 */ s32 m_world;
    /* The resource index of the model's motion, or -1 for none; only added to the resource
     * list. */
    /* 0x08 */ s32 m_motionResource;
    /* The motion, added to the car's m_motionBase, or -1 for no motion control. */
    /* 0x0C */ s32 m_motion;
    /* The car loads the model only when it is set (name inferred). */
    /* 0x10 */ bool m_enabled;
    /* Set for the first model of each row of parts; not read by the car. */
    /* 0x11 */ bool field_0x11;
};
CHECK_SIZEOF(Vehicle::VehicleCarModelData, 0x14);

/* An entry of the list at the end of each car type's data (placeholder name; not read by the car:
 * it is the car move's). */
struct UnkCarTypeEntry_804CDBF0 {
    /* 0x0 */ bool field_0x0;
    /* 0x4 */ int field_0x4;
    /* 0x8 */ int field_0x8;
};
CHECK_SIZEOF(Vehicle::UnkCarTypeEntry_804CDBF0, 0xC);

/* The data of a car type (placeholder name), one per vehicle type 1 to 4 in lbl_804CDAF8. */
struct VehicleCarTypeData {
    /* The resource index of the type's motion data (fn_80012608 gives the car's m_motionBase). */
    /* 0x000 */ int m_motionData;
    /* The resource index of the motion bank (fn_80012684 gives the car's m_motionBanks[0]).
     * Original bug: it is declared with one element here because the models follow at 0x8, but
     * Vehicle::TVehicleCar::Initialize reads three, so it also adds the model index and the world
     * index of m_body[0] to the resource list (USA (GUPE8P) loop at 0x801B8968). This relies on
     * the compiler laying the members out without checks. */
    /* 0x004 */ int m_motionBanks[1];
    /* 0x008 */ VehicleCarModelData m_body[3];
    /* Three rows of three parts; the car loads one row (see Vehicle::TVehicleCar::fn_801B90C0). */
    /* 0x044 */ VehicleCarModelData m_parts[3][3];
    /* 0x0F8 */ UnkCarTypeEntry_804CDBF0 field_0xF8[12];
};
CHECK_SIZEOF(Vehicle::VehicleCarTypeData, 0x188);

/* A loaded model of a car (placeholder name). */
struct VehicleCarModel {
    /* A copy of the resource's clump (fn_80457090), owned. */
    /* 0x0 */ RpClump *m_clump;
    /* 0x4 */ RpWorld *m_world;
    /* 0x8 */ _stMtnPlayWork *m_motion;
    /* 0xC */ Unk80015A7C *m_animator;
};
CHECK_SIZEOF(Vehicle::VehicleCarModel, 0x10);

/* The loaded models of a car (placeholder name); the constructor clears it as a whole. */
struct VehicleCarModels {
    /* 0x00 */ u32 m_motionBase;
    /* Original bug: as m_motionBanks of VehicleCarTypeData, declared with one element but indexed
     * with the model's index (0x801B8E10 and 0x801B9004); only index 0 is ever stored. With the
     * game's data no model with an index above 0 has a motion, so the read past it does not run. */
    /* 0x04 */ unsigned int m_motionBanks[1];
    /* 0x08 */ VehicleCarModel m_body[3];
    /* 0x38 */ VehicleCarModel m_parts[3][3];
};
CHECK_SIZEOF(Vehicle::VehicleCarModels, 0xC8);

/* Vehicle::TVehicleCar (class name from RTTI, with CharInfo and Vehicle::TVehicleBase as its
 * bases): the car vehicles, vehicle types 1 to 4 ("Normal Car", "Open Car", "Armed Car" and
 * "Bike"). It loads the models of its type from lbl_804CDAF8 and leaves the movement to a
 * Vehicle::TVehicleCarMove, which it creates in its constructor and keeps for its lifetime.
 * The method names marked "(name inferred)" and the member names that are not placeholders are
 * inferred. */
class TVehicleCar : public TVehicleBase {
  public:
    /* type must be 1 to 4: it indexes lbl_804CDAF8 without a check. */
    explicit TVehicleCar(int type);
    virtual ~TVehicleCar();

    /* Calls TVehicleBase's, then passes the same pointers to the car move's fn_801BABF8. */
    virtual void SetPosition(const Fn8040Vector3 *position, const UnkRotation3 *rotation);
    /* Copies the car move's field_0x284 position and rotation to the non-null arguments. */
    virtual void GetPosition(Fn8040Vector3 *position, UnkRotation3 *rotation);
    /* Passes the command to the car move's fn_801BDD84, then to TVehicleBase's fn_801B6860 unless
     * bit 1 of its m_flags is set by then. */
    virtual void OnCommand(CharCommand *command);
    /* On the first update calls the car move's fn_801BF52C; then updates the car move with dt
     * (fn_801BE8B0, fn_801BDFA8) and stores its field_0x8 and field_0x14 as the position and the
     * rotation with TVehicleBase's SetPosition. */
    virtual void Update(float dt);
    /* After TVehicleBase's, set the car move's state to 2 and to 1 respectively
     * (fn_801BEE58). */
    virtual void fn_801B62C4();
    virtual void fn_801B6254();
    /* Returns true (TVehicleBase's returns false). */
    virtual bool fn_801B6234();

    /* The hooks of the car types' descriptors call these with their type: they print
     * "<descriptor name>::Initialize" or "<descriptor name>::Finalize". Initialize also sets the
     * flag byte of the vehicle type (fn_801B4850), adds the common resources (fn_801B98F0) and
     * adds every resource of the type's data to the resource list; Finalize clears the common
     * resources' flag (fn_801B98E4). type must be 1 to 4. */
    static void Initialize(int type);
    static void Finalize(int type);
    /* Allocates a car for the vehicle type and constructs it when the allocation succeeds (name
     * inferred). */
    static TVehicleBase *Create(int type);

    /* Releases all models (fn_801B9078), stores a random number below 5 in field_0x170, gets the
     * motion data and bank of the type (fn_801B90FC) and loads the body and the parts of row 0
     * (fn_801B90C0). */
    void fn_801B91A4();
    /* Calls fn_801B9078. */
    void fn_801B9184();
    /* Stores the motion bank (when its index is not negative) and the motion data (when its index
     * is above 0) of the type in m_models. */
    void fn_801B90FC();
    /* Loads the enabled models of the body (fn_801B8E90) and of row of the parts
     * (fn_801B8C68). */
    void fn_801B90C0(int row);
    /* Releases the body (fn_801B8BB4) and all rows of the parts (fn_801B8AFC). */
    void fn_801B9078();
    /* Loads m_models.m_body[index] from the type's data unless it has a clump: a copy of the
     * resource's clump put in the world of its entry of lbl_8051D208 and, when the model has a
     * motion, a motion control from bank m_models.m_motionBanks[index] set to the motion and an
     * Unk80015A7C for the two. */
    void fn_801B8F04(int index);
    /* Calls fn_801B8F04 for each enabled model of the body. */
    void fn_801B8E90();
    /* The same as fn_801B8F04 for m_models.m_parts[row][index]. */
    void fn_801B8CEC(int row, int index);
    /* Calls fn_801B8CEC for each enabled model of row of the parts. */
    void fn_801B8C68(int row);
    /* Releases each model of the body that has a clump: deletes its Unk80015A7C, releases its
     * motion control (fn_8041B884), takes the clump out of its world and destroys it. */
    void fn_801B8BB4();
    /* The same for row of the parts. */
    void fn_801B8AFC(int row);

    /* Cleared by the constructor and set by the first update (name inferred). */
    /* 0x09C */ int m_started;
    /* 0x0A0 */ VehicleCarModels m_models;
    /* 0x168 */ boost::shared_ptr<TVehicleCarMove> m_move;
    /* Stored by fn_801B91A4 (fn_8040EA90(5)); not read by the car. */
    /* 0x170 */ u32 field_0x170;
};
CHECK_SIZEOF(Vehicle::TVehicleCar, 0x174);

/* The data of the vehicle types 1 to 4 (placeholder name). The car move's fn_801BA618 and
 * fn_801BA6D4 read it too. */
extern const VehicleCarTypeData lbl_804CDAF8[4];

/* The descriptor of a car type's gadget type and the record of its vehicle type, kept together
 * (placeholder name). */
struct VehicleCarTypeInfo {
    /* 0x00 */ GadgetTypeInfo m_gadget;
    /* 0x24 */ VehicleTypeInfo m_vehicle;
};
CHECK_SIZEOF(Vehicle::VehicleCarTypeInfo, 0x2C);

} // namespace Vehicle

/* The car types, in vehicle type order (placeholder name). The central descriptor table
 * (lbl_8052B080) points to the m_gadget of each, the vehicle type table (Game/fn_801B4850.cpp) to
 * the m_vehicle of each. */
extern Vehicle::VehicleCarTypeInfo lbl_8053B948[4];

#endif
