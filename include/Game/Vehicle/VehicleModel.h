#ifndef GAME_VEHICLE_VEHICLEMODEL_H
#define GAME_VEHICLE_VEHICLEMODEL_H

#include "Game/Player/ExternalMotion.h"
#include "Game/Math/Geometry.h"
#include "Game/Motion/MotionEventId.h"
#include "boost/function.hpp"
#include "boost/scoped_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

struct MaterialParam;

namespace Vehicle {
class TVehicleBase;

/* The argument of the callback that VehicleModel calls for each event of its motions (type
 * name from the RTTI of the walker model's callback binder, which binds a member of
 * Vehicle::WalkerModelImpl taking it by reference). The model builds it from the event's id and
 * payload pointer (USA (GUPE8P) 0x8022F91C-0x8022F930); member names are inferred. */
struct MotionEventArgs {
    MotionEventArgs(u16 id, void *data) : eventId(id), payload(data) {}

    /* 0x0 */ u16 eventId; /* MotionEventId */
    /* 0x4 */ void *payload;
};
/* Checks the accessed view; the full extent of the type is unknown. */
CHECK_SIZEOF(MotionEventArgs, 0x8);

typedef boost::function1<void, MotionEventArgs &> MotionEventCallback;
CHECK_SIZEOF(MotionEventCallback, 0xC);

} // namespace Vehicle

/* The descriptor records that VehicleModel's constructor reads (struct and field names are
 * inferred from the constructor's code at USA (GUPE8P) 0x8023037C, 0x8022F54C, 0x8022F2DC and
 * 0x8022F154). */

/* One motion of a part (0xC bytes). The constructor resolves resourceIndex to a motion id through
 * ResourceManager::GetMotionId (with the model's resource key) and adds motionOffset; a negative
 * resourceIndex gives the id 0xFFFF. nextMotion is the index of the motion that the model plays
 * when this one ends. */
struct VehicleModelMotionDesc {
    /* 0x0 */ s32 resourceIndex;
    /* 0x4 */ s32 motionOffset;
    /* 0x8 */ s32 nextMotion;
};
CHECK_SIZEOF(VehicleModelMotionDesc, 0xC);

/* One clump of the model (0x14 bytes). clumpResourceIndex is the resource index of the clump,
 * which the constructor clones; parentNodeId is the id of the frame of the first clump that it is
 * attached to. A negative id skips the lookup, and an id whose lookup finds no frame gets the same
 * fallback: the clump is attached to the model's root frame. boneResourceIndex is the resource
 * index of its bones (negative: not animated); motions and motionCount are its motions and
 * their count. */
struct VehicleModelPartDesc {
    /* 0x00 */ s32 parentNodeId;
    /* 0x04 */ s32 clumpResourceIndex;
    /* 0x08 */ s32 boneResourceIndex;
    /* 0x0C */ const VehicleModelMotionDesc *motions;
    /* 0x10 */ s32 motionCount;
};
CHECK_SIZEOF(VehicleModelPartDesc, 0x14);

/* The model descriptor (0x1C bytes). parts/partCount are the clumps and their count; nodeIds has
 * the ids of nodeCount frames of the first clump, which the model looks up (the North American Xbox
 * release prints one that is not there as NodeID, 0x24A040). commands has the driver's motions for
 * each motion of the model; it may be null (no commands). The model keeps the pointer without
 * copying the table (USA (GUPE8P) 0x8023043C-0x80230440), so a table must stay alive as long as the
 * model and have an entry for every motion index the model plays. Only when it is set does the
 * constructor compute the resource offset added to the commands: ResourceManager::GetMotionId's
 * result for commandResourceIndex less commandBaseId. The bird vehicles' models and
 * Vehicle::WalkerModelImpl each pass their own static descriptor. */
struct VehicleModelDesc {
    /* 0x00 */ const VehicleModelPartDesc *parts;
    /* 0x04 */ s32 partCount;
    /* 0x08 */ const u32 *nodeIds;
    /* 0x0C */ s32 nodeCount;
    /* 0x10 */ const ExternalMotion *commands;
    /* 0x14 */ s32 commandResourceIndex;
    /* 0x18 */ s32 commandBaseId;
};
CHECK_SIZEOF(VehicleModelDesc, 0x1C);

/* A vehicle model: the clumps, motions and frames that a descriptor lists, owned through a
 * 0x6C-byte implementation object (defined in VehicleModel.cpp, with the code). The North American
 * Xbox release names the class in a message of the function that looks up its frames (0x24A040) and
 * GetFrameMatrix in one of the function at 0x249E80. The other method names are inferred from
 * their bodies and Impl. The methods forward to the owned object without checking it: nothing
 * handles a failed allocation, so they rely on the constructor having succeeded. */
class VehicleModel {
  public:
    class Impl;

    /* Builds the model from desc with the resources under resourceKey; owner must outlive it.
     * Nothing is checked: the allocations must succeed, the resource and world managers must exist,
     * the world index of each cloned clump must name an existing world, and the first part's clump
     * must exist whenever a part or nodeIds gives an id (those lookups search it). A part with
     * bones needs its clump and bone resources. */
    VehicleModel(Vehicle::TVehicleBase *owner, int resourceKey, const VehicleModelDesc *desc);
    ~VehicleModel();

    /* Keeps parameters (not a copy); every update copies them into the model's own parameters,
     * which its clumps use, so they must stay alive until a later call replaces them. Null stops
     * the copying and resets the model's alpha factor to 1.0 via MaterialParam::SetAlphaFactor
     * (behaviour from USA (GUPE8P) 0x8022FB20 and 0x80230030). */
    void SetMaterialParam(const MaterialParam *parameters);
    /* Whether the first clump's motion has ended: false when the first clump has no motion
     * (behaviour from 0x8022FB54). Reads the first part directly, so desc needs one. */
    bool IsMotionFinished();
    /* Shows the model's clumps when hidden (clears Impl::FLAG_HIDDEN). */
    void Show();
    /* Hides the model's clumps when visible (sets Impl::FLAG_HIDDEN). */
    void Hide();
    /* Returns the implementation object (an out-of-line member at USA (GUPE8P) 0x8022ECB4; its
     * only caller is GetMotion, while the other methods use m_impl directly). */
    Impl *GetImpl() const;
    /* Empties the motion event callback. */
    void ClearMotionEventCallback();
    /* Sets the motion event callback to a copy of callback. The callback gets the event on the
     * stack and its payload pointer as the motion data lends it: both are valid only during the
     * call. */
    void SetMotionEventCallback(const Vehicle::MotionEventCallback &callback);
    /* The current frame of the first clump's motion, or 0.0 when it has none. Reads the first
     * part directly, so desc needs one. */
    float GetFrame() const;
    /* The matrix of the frame at index in the descriptor's frame list; index is not checked. */
    Matrix34 *GetFrameMatrix(int index);
    /* The index of the current motion. */
    int GetMotion();
    /* Starts motion (see Impl::SetMotion): motion must be nonnegative and below the motion count
     * of every clump with bones, and so must the next motion each of them names. */
    void SetMotion(int motion, float blend);
    /* Advances the model by dt. While the owner's character lives, its m_frameTime must not be
     * null: the motions run at its scale. */
    void Update(float dt);
    void SetTransform(const Vector3 *position, const Angle3 *rotation);

    /* 0x0 */ boost::scoped_ptr<Impl> m_impl;
};
CHECK_SIZEOF(VehicleModel, 0x4);

#endif
