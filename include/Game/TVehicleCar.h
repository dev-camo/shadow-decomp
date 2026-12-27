#ifndef GAME_TVEHICLECAR_H
#define GAME_TVEHICLECAR_H

#include "Game/GadgetTypeInfo.h"
#include "Game/TVehicleBase.h"
#include "Game/VehicleTask.h"
#include "Game/WorldIndex.h"
#include "Game/fn_801B982C.h"
#include "Game/fn_8040_vector_types.h"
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

/* One model of a car kind (placeholder name; the field names are inferred from the loaders in
 * Game/TVehicleCar.cpp). Only m_model and m_motionResource are resource indices (key
 * RESOURCE_VEHICLE): Vehicle::TVehicleCar::Initialize adds m_model of every model and
 * m_motionResource of the parts to the resource requests when they are not negative. m_world
 * selects a world and m_motion is an offset from the car's motion base; neither is a resource,
 * although the original bug at VehicleCarKindData::m_boneData adds m_body[0]'s m_model and m_world
 * as two more. m_model and m_motion are s32 (long; type inferred from the code): the loaders test
 * them and read them again where they use them (USA (GUPE8P) 0x801B8D5C and 0x801B8DF4), which this
 * compiler does for long fields and not for int ones (measured). m_motionResource is s32 like them;
 * the code does not determine its type (int gives the same code). m_world is an enumeration: the
 * PS2 release (SLUS-21261) reads it as one byte (0x402378 and 0x4025D0). */
struct VehicleCarModelData {
    /* The resource index of the clump, or -1 for none (the loaders load no model then). */
    /* 0x00 */ s32 m_model;
    /* The world that the clump is put in (not a resource index). */
    /* 0x04 */ WorldIndex m_world;
    /* The resource index of the model's motion, or -1 for none. Only Initialize reads it, for the
     * parts, to add it to the resource requests. */
    /* 0x08 */ s32 m_motionResource;
    /* The motion as an offset from the car's m_models.m_motionBase, or -1 for no motion control
     * (not a resource index). */
    /* 0x0C */ s32 m_motion;
    /* The car loads the model only when it is set (name inferred). */
    /* 0x10 */ bool m_enabled;
    /* Set for the first model of each row of parts; not read by the car. */
    /* 0x11 */ bool field_0x11;
};
CHECK_SIZEOF(Vehicle::VehicleCarModelData, 0x14);

/* An entry of the list at the end of each car kind's data (placeholder name; not read by the car:
 * it is the car move's). */
struct UnkCarKindEntry_804CDBF0 {
    /* 0x0 */ bool field_0x0;
    /* 0x4 */ int field_0x4;
    /* 0x8 */ int field_0x8;
};
CHECK_SIZEOF(Vehicle::UnkCarKindEntry_804CDBF0, 0xC);

/* The data of a car kind (placeholder name), one per vehicle kind 1 to 4 in lbl_804CDAF8. */
struct VehicleCarKindData {
    /* The resource index of the kind's motion data (ResourceManager::GetMotionId gives
     * the car's m_motionBase). */
    /* 0x000 */ int m_motionData;
    /* The resource index of the kind's bones (ResourceManager::GetBoneId gives the
     * car's m_boneIds[0]). Original bug: it is declared with one element here because the models
     * follow at 0x8, but Vehicle::TVehicleCar::Initialize reads three, so it also adds the model
     * index and the world index of m_body[0] to the resource requests (USA (GUPE8P) loop at
     * 0x801B8968). This relies on the compiler laying the members out without checks. */
    /* 0x004 */ int m_boneData[1];
    /* 0x008 */ VehicleCarModelData m_body[3];
    /* Three rows of three parts; the car loads one row (see Vehicle::TVehicleCar::fn_801B90C0). */
    /* 0x044 */ VehicleCarModelData m_parts[3][3];
    /* 0x0F8 */ UnkCarKindEntry_804CDBF0 field_0xF8[12];
};
CHECK_SIZEOF(Vehicle::VehicleCarKindData, 0x188);

/* A loaded model of a car (placeholder name). */
struct VehicleCarModel {
    /* A copy of the resource's clump (RpClumpClone), owned. */
    /* 0x0 */ RpClump *m_clump;
    /* 0x4 */ RpWorld *m_world;
    /* 0x8 */ _stMtnPlayWork *m_motion;
    /* 0xC */ MotionBinding *m_motionBinding;
};
CHECK_SIZEOF(Vehicle::VehicleCarModel, 0x10);

/* The loaded models of a car (placeholder name); the constructor clears it as a whole. */
struct VehicleCarModels {
    /* 0x00 */ u32 m_motionBase;
    /* Original bug: as m_boneData of VehicleCarKindData, declared with one element but indexed
     * with the model's index (0x801B8E10 and 0x801B9004); only index 0 is ever stored. With the
     * game's data no model with an index above 0 has a motion, so the read past it does not run. */
    /* 0x04 */ unsigned int m_boneIds[1];
    /* 0x08 */ VehicleCarModel m_body[3];
    /* 0x38 */ VehicleCarModel m_parts[3][3];
};
CHECK_SIZEOF(Vehicle::VehicleCarModels, 0xC8);

/* Vehicle::TVehicleCar (class name from RTTI, with CharInfo and Vehicle::TVehicleBase as its
 * bases): the car vehicles, vehicle kinds 1 to 4 ("Normal Car", "Open Car", "Armed Car" and
 * "Bike"). It loads the models of its kind from lbl_804CDAF8 and leaves the movement to a
 * Vehicle::TVehicleCarMove, which it creates in its constructor and keeps for its lifetime.
 * The method names marked "(name inferred)" and the member names that are not placeholders are
 * inferred.
 * Unchecked contracts: m_move holds the car move from the constructor on and is empty only when
 * its allocation failed; Update, SetPosition, GetPosition, OnCommand, fn_801B62C4 and fn_801B6254
 * use it without a check. Rows and model indices must be 0 to 2; nothing checks them. */
class TVehicleCar : public TVehicleBase {
  public:
    /* kind must be 1 to 4: it indexes lbl_804CDAF8 without a check. */
    explicit TVehicleCar(int kind);
    virtual ~TVehicleCar();

    /* Calls TVehicleBase's, then passes the same pointers to the car move's fn_801BABF8. Neither
     * may be null: TVehicleBase's copies both without a check. */
    virtual void SetPosition(const Vector3 *position, const UnkRotation3 *rotation);
    /* Copies the car move's position and rotation (fn_801B92D8) to the non-null arguments. */
    virtual void GetPosition(Vector3 *position, UnkRotation3 *rotation);
    /* Passes the command to the car move's fn_801BDD84, then to TVehicleBase's fn_801B6860 unless
     * it is marked as received by then. command must not be null. */
    virtual void OnCommand(CharCommand *command);
    /* On the first update calls the car move's fn_801BF52C; then updates the car move with dt
     * (fn_801BE8B0, fn_801BDFA8) and stores its field_0x8 and field_0x14 as the position and the
     * rotation with TVehicleBase's SetPosition. */
    virtual void Update(float dt);
    /* After TVehicleBase's, set the car move's state to 2 and to 1 respectively
     * (fn_801BEE58). */
    virtual void fn_801B62C4(const boost::weak_ptr<CharInfo> &character);
    virtual void fn_801B6254();
    /* Returns true (TVehicleBase's returns false). */
    virtual bool fn_801B6234();

    /* The hooks of the car kinds' descriptors call these with their kind: they print
     * "<descriptor name>::Initialize" or "<descriptor name>::Finalize". Initialize also sets the
     * flag byte of the vehicle kind (fn_801B4850), requests the common resources (fn_801B98F0)
     * and adds the kind's resources to the resource requests: its bones, its motion data, the
     * m_model of each body model and the m_model and m_motionResource of each part, each one when
     * it is not negative except the motion data (see VehicleCarModelData and the original bug at
     * VehicleCarKindData::m_boneData). Finalize clears the common resources' request latch
     * (fn_801B98E4). kind must be 1 to 4. */
    static void Initialize(int kind);
    static void Finalize(int kind);
    /* Allocates a car for the vehicle kind and constructs it when the allocation succeeds (name
     * inferred). */
    static TVehicleBase *Create(int kind);

    /* Releases all models (fn_801B9078), stores a random number below 5 in field_0x170, gets the
     * motion data and the bones of the kind (fn_801B90FC) and loads the body and the parts of row 0
     * (fn_801B90C0). */
    void fn_801B91A4();
    /* Calls fn_801B9078. */
    void fn_801B9184();
    /* Stores the bone id (when its index is not negative) and the motion id (when its index is
     * above 0) of the kind in m_models. */
    void fn_801B90FC();
    /* Loads the enabled models of the body (fn_801B8E90) and of row of the parts
     * (fn_801B8C68). */
    void fn_801B90C0(int row);
    /* Releases the body (fn_801B8BB4) and all rows of the parts (fn_801B8AFC). */
    void fn_801B9078();
    /* Loads m_models.m_body[index] from the kind's data unless it has a clump: a copy of the
     * resource's clump put in the world of its world table entry and, when the model has a motion,
     * a motion control with the bones m_models.m_boneIds[index] set to the motion and a
     * MotionBinding for the two. Unchecked: the resource manager (ResourceManager::Instance) must
     * exist; when the resource has a clump, its copy (RpClumpClone), the world (GetWorld) and, for
     * a model with a motion, the motion control (stMtnCreatePlayWork) are used without a null
     * check. */
    void fn_801B8F04(int index);
    /* Calls fn_801B8F04 for each enabled model of the body. */
    void fn_801B8E90();
    /* The same as fn_801B8F04 for m_models.m_parts[row][index]. */
    void fn_801B8CEC(int row, int index);
    /* Calls fn_801B8CEC for each enabled model of row of the parts. */
    void fn_801B8C68(int row);
    /* Releases the models of the body (ReleaseBodyModel). */
    void fn_801B8BB4();
    /* Releases the models of row of the parts (ReleasePartModel). */
    void fn_801B8AFC(int row);
    /* Releases m_models.m_body[index] when it has a clump: deletes its MotionBinding, releases its
     * motion control (stMtnDestroyPlayWork), takes the clump out of its world and destroys it (name
     * inferred). Inferred to be an inline function of the original, like ReleasePartModel: the
     * North American Xbox release has both as functions of their own (0x2409E0 and 0x2404B0),
     * called for each index. Here they are expanded. fn_801B8BB4 and fn_801B8AFC, short as they
     * are, stay calls in fn_801B9078, because each contains a call that could be expanded as
     * well. */
    void ReleaseBodyModel(int index);
    /* The same for m_models.m_parts[row][index] (name inferred). */
    void ReleasePartModel(int row, int index);

    /* Cleared by the constructor and set by the first update (name inferred). */
    /* 0x09C */ int m_started;
    /* 0x0A0 */ VehicleCarModels m_models;
    /* 0x168 */ boost::shared_ptr<TVehicleCarMove> m_move;
    /* Stored by fn_801B91A4 (RandomInt(5)); not read by the car. */
    /* 0x170 */ u32 field_0x170;
};
CHECK_SIZEOF(Vehicle::TVehicleCar, 0x174);

/* The data of the vehicle kinds 1 to 4 (placeholder name). The car move's fn_801BA618 and
 * fn_801BA6D4 read it too. */
extern const VehicleCarKindData lbl_804CDAF8[4];

/* The descriptor of a car kind's gadget type and the record of its vehicle kind, kept together
 * (placeholder name). */
struct VehicleCarKindInfo {
    /* 0x00 */ GadgetTypeInfo m_gadget;
    /* 0x24 */ VehicleKindInfo m_vehicle;
};
CHECK_SIZEOF(Vehicle::VehicleCarKindInfo, 0x2C);

} // namespace Vehicle

/* The car kinds, in vehicle kind order (placeholder name). The central descriptor table
 * (g_gadgetTypeInfos) points to the m_gadget of each, the vehicle kind table (Game/fn_801B4850.cpp)
 * to the m_vehicle of each. */
extern Vehicle::VehicleCarKindInfo lbl_8053B948[4];

#endif
