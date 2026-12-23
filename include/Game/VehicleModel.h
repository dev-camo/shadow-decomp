#ifndef GAME_VEHICLEMODEL_H
#define GAME_VEHICLEMODEL_H

#include "Game/UnkModelCommand_804CD558.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/function.hpp"
#include "boost/scoped_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

struct Unk801A35ACParameters;

namespace Vehicle {
class TVehicleBase;

/* The argument of the callback that VehicleModel calls for each event of its motions (type
 * name from the RTTI of the walker model's callback binder, which binds a member of
 * Vehicle::WalkerModelImpl taking it by reference). The model builds it from the event's id and
 * payload pointer (USA (GUPE8P) 0x8022F91C-0x8022F930); member names are inferred. */
struct MotionEventArgs {
    MotionEventArgs(u16 id, void *data) : field_0x0(id), field_0x4(data) {}

    /* 0x0 */ u16 field_0x0;
    /* 0x4 */ void *field_0x4;
};
/* Checks the accessed view; the full extent of the type is unknown. */
CHECK_SIZEOF(MotionEventArgs, 0x8);

typedef boost::function1<void, MotionEventArgs &> MotionEventCallback;
CHECK_SIZEOF(MotionEventCallback, 0xC);

} // namespace Vehicle

/* The descriptor records that VehicleModel's constructor reads (placeholder names, after the
 * first static instances, the Air Wing model's at USA (GUPE8P) 0x804CD558-0x804CD5E4; the field
 * roles are inferred from the constructor's code at 0x8023037C, 0x8022F54C, 0x8022F2DC and
 * 0x8022F154). */

/* One motion of a group (0xC bytes). The constructor resolves field_0x0 to a motion id through
 * UnkResourceManager_800122D4::GetMotionId (with the model's resource key) and adds field_0x4; a
 * negative field_0x0 gives the id 0xFFFF. field_0x8 is the index of the motion that the model plays
 * when this one ends. */
struct UnkModelPart_804CD594 {
    /* 0x0 */ s32 field_0x0;
    /* 0x4 */ s32 field_0x4;
    /* 0x8 */ s32 field_0x8;
};
CHECK_SIZEOF(UnkModelPart_804CD594, 0xC);

/* One clump of the model (0x14 bytes). field_0x4 is the resource index of the clump, which the
 * constructor clones; field_0x0 is the id of the frame of the first clump that it is attached to.
 * A negative id skips the lookup, and an id whose lookup finds no frame gets the same fallback:
 * the clump is attached to the model's root frame. field_0x8 is the resource index of its motion
 * set (negative: not animated); field_0xC and field_0x10 are its motions and their count. */
struct UnkModelGroup_804CD5D0 {
    /* 0x00 */ s32 field_0x00;
    /* 0x04 */ s32 field_0x04;
    /* 0x08 */ s32 field_0x08;
    /* 0x0C */ const UnkModelPart_804CD594 *field_0x0C;
    /* 0x10 */ s32 field_0x10;
};
CHECK_SIZEOF(UnkModelGroup_804CD5D0, 0x14);

/* The model descriptor (0x1C bytes). field_0x00/field_0x04 are the clumps and their count; nodeIds
 * has the ids of nodeCount frames of the first clump, which the model looks up (the North American
 * Xbox release prints one that is not there as NodeID, 0x24A040). field_0x10 has one command entry
 * per motion; it may be null (no commands). The model keeps the pointer without copying the table
 * (USA (GUPE8P) 0x8023043C-0x80230440), so a table must stay alive as long as the model and have an
 * entry for every motion index the model plays. Only when it is set does the constructor compute
 * the resource offset added to the commands: UnkResourceManager_800122D4::GetMotionId's result for
 * field_0x14 less field_0x18. The bird vehicles' models and the vehicle code at USA (GUPE8P)
 * 0x8020E5B0 each pass their own static descriptor. */
struct UnkModelDesc_804CD5E4 {
    /* 0x00 */ const UnkModelGroup_804CD5D0 *field_0x00;
    /* 0x04 */ s32 field_0x04;
    /* 0x08 */ const u32 *nodeIds;
    /* 0x0C */ s32 nodeCount;
    /* 0x10 */ const UnkModelCommand_804CD558 *field_0x10;
    /* 0x14 */ s32 field_0x14;
    /* 0x18 */ s32 field_0x18;
};
CHECK_SIZEOF(UnkModelDesc_804CD5E4, 0x1C);

/* A vehicle model: the clumps, motions and frames that a descriptor lists, owned through a
 * 0x6C-byte implementation object (defined in VehicleModel.cpp, with the code). The North American
 * Xbox release names the class in a message of the function that looks up its frames (0x24A040) and
 * GetFrameMatrix in one of the function at 0x249E80. The methods forward to the owned object
 * without checking it: nothing handles a failed allocation, so they rely on the constructor having
 * succeeded. */
class VehicleModel {
  public:
    class Impl;

    /* Builds the model from desc with the resources under resourceKey; owner must outlive it.
     * Nothing is checked: the allocations must succeed, the resource and world managers must exist,
     * the world index of each cloned clump must name an existing world, and the first group's clump
     * must exist whenever a group or nodeIds gives an id (those lookups search it). A group with a
     * motion set needs its clump and motion resources. */
    VehicleModel(Vehicle::TVehicleBase *owner, int resourceKey, const UnkModelDesc_804CD5E4 *desc);
    ~VehicleModel();

    /* Keeps parameters (not a copy); every update copies them into the model's own parameters,
     * which its clumps use, so they must stay alive until a later call replaces them. Null stops
     * the copying and sets the first two values of field_0x10 of the model's parameters to 1.0
     * (behaviour from USA (GUPE8P) 0x8022FB20 and 0x80230030). */
    void fn_8022EC24(const Unk801A35ACParameters *parameters);
    /* Whether the first clump's motion has ended: false when the first clump has no motion
     * (behaviour from 0x8022FB54). Reads the first group directly, so desc needs one. */
    bool fn_8022EC48();
    void fn_8022EC6C();
    void fn_8022EC90();
    /* Returns the implementation object (an out-of-line member at USA (GUPE8P) 0x8022ECB4; its
     * only caller is fn_8022EF0C, while the other methods use m_impl directly). */
    Impl *fn_8022ECB4() const;
    /* Empties the motion event callback. */
    void fn_8022ECBC();
    /* Sets the motion event callback to a copy of callback. The callback gets the event on the
     * stack and its payload pointer as the motion data lends it: both are valid only during the
     * call. */
    void fn_8022ED14(const Vehicle::MotionEventCallback &callback);
    /* The current frame of the first clump's motion, or 0.0 when it has none. Reads the first
     * group directly, so desc needs one. */
    float fn_8022EEC4() const;
    /* The matrix of the frame at index in the descriptor's frame list; index is not checked. */
    Matrix34 *GetFrameMatrix(int index);
    /* The index of the current motion. */
    int fn_8022EF0C();
    /* Starts motion (see Impl::SetMotion): motion must be nonnegative and below the motion count
     * of every clump with a motion set, and so must the next motion each of them names. */
    void fn_8022EF30(int motion, float blend);
    /* Advances the model by dt. While the owner's character lives, the pointer at its offset 0x60
     * must reach at least two readable floats (the second is the motion speed). */
    void fn_8022EF54(float dt);
    void fn_8022EF78(const Vector3 *position, const UnkRotation3 *rotation);

    /* 0x0 */ boost::scoped_ptr<Impl> m_impl;
};
CHECK_SIZEOF(VehicleModel, 0x4);

#endif
