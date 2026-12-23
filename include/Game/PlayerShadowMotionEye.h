#ifndef GAME_PLAYERSHADOWMOTIONEYE_H
#define GAME_PLAYERSHADOWMOTIONEYE_H

#include "Game/Task.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include <vector>
#include "layout_check.h"

namespace Player {
class PlayerBase;

namespace Shadow {

struct UnkMotionResources_800B0D3C;
/* The 0x90-byte implementation object owned by MotionEye (0x800B623C constructs it; type name
 * unknown). */
class UnkMotionEyeImpl_800B623C;

/* Player::Shadow::MotionEye (class name and Task base from RTTI): a task that ShadowMotion creates
 * (0x800B4BD0) and forwards calls to. Method names are placeholders; parameter and return types
 * follow ShadowMotion's calls and the recovered bodies. Preconditions: the owner shared_ptr passed
 * to the constructor must be non-null with a non-null owner->field_0x230, both the internal
 * implementation and eyelid subobject allocations must succeed (the constructor calls
 * LoadResources -> Show, which dereferences the eyelid subobject without a null check, and all
 * forwarding methods dereference m_impl and its eyelid subobject without null checks), and for any
 * non-null eyelid source clump in resources.field_0x30[0..4], RpClumpClone (clump clone) must
 * succeed because the eyelid subobject constructor queries the clone's world index without a null
 * check. */
class MotionEye : public Task {
  public:
    MotionEye(Task *parent, const boost::shared_ptr<PlayerBase> &owner,
              const UnkMotionResources_800B0D3C &resources);

    /* Returns the active eyelid frame index (0..4) from the eyelid subobject (behaviour from body;
     * used by ShadowMotion at 0x800B4B00). */
    int fn_800B5B90();
    /* Detaches the eye clumps from their RenderWare worlds and hides the active eyelid clump
     * (behaviour from body). */
    void fn_800B5BC4();
    /* Attaches the eye clumps to their RenderWare worlds and shows the active eyelid clump
     * (behaviour from body). */
    void fn_800B5BE8();
    /* Appends both eye clump pointers (even if null) and the active eyelid clump pointer (when
     * non-null) to objects (behaviour from body). The appended pointers are borrowed from this
     * task's owned clumps and remain valid only while this task stays alive. */
    void fn_800B5C0C(std::vector<void *> &objects);
    /* No-op hook called by ShadowMotion at 0x800B4E0C (empty body in original). */
    void fn_800B5C30();

    virtual ~MotionEye();
    /* Updates the eye clump frames from the head motion record and steps the eyelid blink state
     * using *owner->field_0x60 (dt argument is unused; behaviour from body). Preconditions:
     * owner->field_0x60 must be non-null; any non-null eye or active eyelid clump must have a
     * non-null parent RwFrame, and the head motion record cached from owner->field_0x230 at
     * construction together with the matrix it addresses (field_0x0) must remain live and non-null
     * for every clump update. */
    virtual void Update(float dt);

    /* 0x28 */ boost::scoped_ptr<UnkMotionEyeImpl_800B623C> m_impl;

  private:
    /* Copying is disabled: Task's tree links and boost::scoped_ptr cannot be copied. Declared and
     * not defined. */
    MotionEye(const MotionEye &);
    MotionEye &operator=(const MotionEye &);
};
CHECK_SIZEOF(MotionEye, 0x30);

} // namespace Shadow
} // namespace Player

#endif
