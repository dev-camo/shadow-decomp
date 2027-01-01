#ifndef GAME_VEHICLE_VEHICLECAR_H
#define GAME_VEHICLE_VEHICLECAR_H

#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Vehicle/VehicleBase.h"
#include "Game/Vehicle/Vehicle.h"
#include "Game/System/WorldIndex.h"
#include "Game/Vehicle/VehicleCarDriver.h"
#include "Game/Vehicle/CarTypes.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharCommand;
class MotionBinding;
struct RpClump;
struct RpWorld;
struct _stMtnPlayWork;

namespace Vehicle {

class TVehicleCarMove;

/* One model of a car type (name inferred, like the field names). Only m_model and m_boneData are
 * resource indices (key RESOURCE_VEHICLE): Initialize adds m_model of every model and m_boneData of
 * the damage models to the resource requests when they are not negative. m_model and m_motion are
 * s32 (long; type inferred from the code): the loaders test them and read them again where they use
 * them (USA (GUPE8P) 0x801B8D5C and 0x801B8DF4), which this compiler does for long fields and not
 * for int ones (measured). m_boneData is s32 like them; the code does not determine its type (int
 * gives the same code). m_world is an enumeration: the PS2 release (SLUS-21261) reads it as one
 * byte (0x402378 and 0x4025D0). */
struct VehicleCarModelData {
    /* The resource index of the clump, or -1 for none (the loaders load no model then). */
    /* 0x00 */ s32 m_model;
    /* The world that the clump is put in. */
    /* 0x04 */ WorldIndex m_world;
    /* The resource index of the bones of the model's motion, or -1 for none, for example
     * JEEPBODYDAMAGE1.BON. Only Initialize reads it, for the damage models. */
    /* 0x08 */ s32 m_boneData;
    /* The number of the motion in the car type's motion data, or -1 for none. */
    /* 0x0C */ s32 m_motion;
    /* The car loads the model only when it is set. */
    /* 0x10 */ bool m_enabled;
    /* Set for the body of each damage level; not read. */
    /* 0x11 */ bool field_0x11;
};
CHECK_SIZEOF(Vehicle::VehicleCarModelData, 0x14);

/* Where one CarPart is (name inferred, like the field names). */
struct VehicleCarPartData {
    /* The part belongs to a common model; otherwise to a model of the damage level in use. */
    /* 0x0 */ bool m_isCommon;
    /* The CarCommonModel or the CarDamageModel, or -1 for a part that the car does not have (no
     * function tests this). */
    /* 0x4 */ int m_model;
    /* The number of the frame in the model (nRenderWare::SearchFrameFromFrameID). */
    /* 0x8 */ int m_frame;
};
CHECK_SIZEOF(Vehicle::VehicleCarPartData, 0xC);

/* What a car type is made of (name inferred). */
struct VehicleCarKindData {
    /* The resource index of the motion data (ResourceManager::GetMotionId gives the car's
     * m_motionBase). */
    /* 0x000 */ int m_motionData;
    /* ResourceManager::GetBoneId takes this index to get the car's m_boneIds[0]. Only one index
     * fits before m_commonModels. The original Initialize reads three (USA (GUPE8P) 0x801B8968), so
     * it also requests the files at m_commonModels[0].m_model and m_commonModels[0].m_world.
     * Non-matching builds read those fields by name. */
    /* 0x004 */ int m_boneData[1];
    /* 0x008 */ VehicleCarModelData m_commonModels[CAR_COMMON_MODEL_COUNT];
    /* 0x044 */ VehicleCarModelData m_damageModels[CAR_DAMAGE_LEVEL_COUNT][CAR_DAMAGE_MODEL_COUNT];
    /* 0x0F8 */ VehicleCarPartData m_parts[CAR_PART_COUNT];
};
CHECK_SIZEOF(Vehicle::VehicleCarKindData, 0x188);

/* A loaded model of a car (name inferred). */
struct VehicleCarModel {
    /* A copy of the resource's clump (RpClumpClone), owned. */
    /* 0x0 */ RpClump *m_clump;
    /* 0x4 */ RpWorld *m_world;
    /* 0x8 */ _stMtnPlayWork *m_motion;
    /* 0xC */ MotionBinding *m_motionBinding;
};
CHECK_SIZEOF(Vehicle::VehicleCarModel, 0x10);

/* The loaded models of a car (name inferred); the constructor clears it as a whole. */
struct VehicleCarModels {
    /* 0x00 */ u32 m_motionBase;
    /* Original bug: as m_boneData of VehicleCarKindData, declared with one element but indexed with
     * the model's number (0x801B8E10 and 0x801B9004); only index 0 is ever stored. With the game's
     * data only the bodies have a motion, and their number is 0, so the read past it does not
     * run. */
    /* 0x04 */ unsigned int m_boneIds[1];
    /* 0x08 */ VehicleCarModel m_commonModels[CAR_COMMON_MODEL_COUNT];
    /* 0x38 */ VehicleCarModel m_damageModels[CAR_DAMAGE_LEVEL_COUNT][CAR_DAMAGE_MODEL_COUNT];
};
CHECK_SIZEOF(Vehicle::VehicleCarModels, 0xC8);

/* Vehicle::TVehicleCar (class name from RTTI, with CharInfo and Vehicle::TVehicleBase as its
 * bases): the three cars and the bike, Kind::NormalCar through Kind::Bike. It loads its models from
 * g_vehicleCarKindData; its constructor creates a Vehicle::TVehicleCarMove, which moves it for as
 * long as it lives. The names of its functions and members are inferred. Unchecked contracts:
 * m_move is empty only when its allocation failed; Update, SetTransform, GetSeatTransform,
 * OnCommand, StartDriving and StopDriving use it without a check. Nothing checks the damage levels
 * and the numbers of the models. */
class TVehicleCar : public TVehicleBase {
  public:
    /* The values of m_state (names inferred). */
    enum State {
        STATE_START = 0, /* the first update calls TVehicleCarMove::Start */
        STATE_RUNNING = 1
    };

    /* kind must be in the range Kind::NormalCar through Kind::Bike. It indexes g_vehicleCarKindData
     * without a check. */
    explicit TVehicleCar(Kind::Id kind);
    virtual ~TVehicleCar();

    /* Calls TVehicleBase's, then passes the same pointers to the car move's Reset. Neither may be
     * null: TVehicleBase's copies both without a check. */
    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation);
    /* Copies the position and the rotation of the driver's seat to the arguments that are not
     * null. */
    virtual void GetSeatTransform(Vector3 *position, Angle3 *rotation);
    /* Passes the command to the car move's OnCommand, then to TVehicleBase's ForwardCommandToDriver
     * unless it is marked as received by then. command must not be null. */
    virtual void OnCommand(CharCommand *command);
    /* On the first update calls the car move's Start; then updates the car move with dt (Update,
     * UpdateModels) and takes over its position and rotation (TVehicleBase's SetTransform). */
    virtual void Update(float dt);
    /* After TVehicleBase's, set the car move's state to CAR_STATE_DRIVEN and to CAR_STATE_IDLE. */
    virtual void StartDriving(const boost::weak_ptr<CharInfo> &character);
    virtual void StopDriving();
    /* Returns true (TVehicleBase's returns false). */
    virtual bool DisappearsWhenIdle();

    /* The hooks of the car descriptors call these with their kind (Kind::NormalCar through
     * Kind::Bike). They print "<descriptor name>::Initialize" or "<descriptor name>::Finalize".
     * Initialize makes the kind available (Vehicle::SetAvailable) and requests the driver's motions
     * (CarDriverMotions::Request) and the bones, motion data and models of this kind. It skips
     * negative indices except for the motion data (see VehicleCarModelData and the original bug at
     * VehicleCarKindData::m_boneData). Finalize calls CarDriverMotions::ClearRequest. */
    static void Initialize(Kind::Id kind);
    static void Finalize(Kind::Id kind);
    /* Allocates a car for the vehicle kind and constructs it when the allocation succeeds. */
    static TVehicleBase *Create(Kind::Id kind);

    /* Gives the car the models of an undamaged one, after CleanupModels. */
    void SetupModels();
    /* Calls ReleaseModels, nothing else. */
    void CleanupModels();
    /* Stores the bone id (when its index is not negative) and the motion id (when its index is
     * above 0) of the kind in m_models. */
    void SetupMotionIds();
    void LoadModels(CarDamageLevel level);
    /* Releases the common models and those of all damage levels. */
    void ReleaseModels();
    /* Loads the model from the kind's data unless it has a clump: a copy of the resource's clump,
     * put in its world, and, when the model has a motion, a motion control with that motion and a
     * MotionBinding for the two. Unchecked: the resource manager (ResourceManager::Instance) must
     * exist; when the resource has a clump, its copy (RpClumpClone), the world (GetWorld) and, for
     * a model with a motion, the motion control (stMtnCreatePlayWork) are used without a null
     * check. */
    void LoadCommonModel(CarCommonModel model);
    /* Loads the common models that are enabled. */
    void LoadCommonModels();
    /* The same as LoadCommonModel for a model of a damage level. */
    void LoadDamageModel(CarDamageLevel level, CarDamageModel model);
    void LoadDamageModels(CarDamageLevel level);
    void ReleaseCommonModels();
    void ReleaseDamageModels(CarDamageLevel level);
    /* Releases the model when it has a clump: deletes its MotionBinding, releases its motion
     * control (stMtnDestroyPlayWork), takes the clump out of its world and destroys it. Inferred to
     * be an inline function of the original, like ReleaseDamageModel: the North American Xbox
     * release has both as functions of their own (0x2409E0 and 0x2404B0), called for each number.
     * Here they are expanded. ReleaseCommonModels and ReleaseDamageModels, short as they are, stay
     * calls in ReleaseModels, because each contains a call that could be expanded as well. */
    void ReleaseCommonModel(CarCommonModel model);
    void ReleaseDamageModel(CarDamageLevel level, CarDamageModel model);

    /* 0x09C */ State m_state;
    /* 0x0A0 */ VehicleCarModels m_models;
    /* 0x168 */ boost::shared_ptr<TVehicleCarMove> m_move;
    /* SetupModels stores a random number below 5 in it (RandomInt); nothing reads it. */
    /* 0x170 */ u32 field_0x170;
};
CHECK_SIZEOF_GC(Vehicle::TVehicleCar, 0x174);
CHECK_SIZEOF_PS2(Vehicle::TVehicleCar, 0x1A0);

/* The entries for the four car types (CarType), that is, for Kind::NormalCar through Kind::Bike
 * (name inferred). */
extern const VehicleCarKindData g_vehicleCarKindData[4];

/* The gadget type descriptor and vehicle description for one car kind (name inferred). */
struct VehicleCarKindInfo {
    /* 0x00 */ GadgetTypeInfo m_gadget;
    /* 0x24 */ Description m_vehicle;
};
CHECK_SIZEOF(Vehicle::VehicleCarKindInfo, 0x2C);

} // namespace Vehicle

/* g_gadgetTypeInfos points to m_gadget and the vehicle kind table to m_vehicle.
 * The four records follow the order of the vehicle kinds (name inferred). */
extern Vehicle::VehicleCarKindInfo g_vehicleCarKindInfo[4];

#endif
