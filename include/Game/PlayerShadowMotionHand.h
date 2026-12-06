#ifndef GAME_PLAYERSHADOWMOTIONHAND_H
#define GAME_PLAYERSHADOWMOTIONHAND_H

#include "Game/Task.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include <vector>
#include "layout_check.h"

struct _stMtnPlayWork;
struct Fn8040Matrix34;

namespace Player {
class PlayerBase;
struct UnkExternalMotionArgs_8009A6A4;

namespace Shadow {

struct UnkMotionResources_800B0D3C;
/* The 0x124-byte implementation object owned by MotionHand (0x800B0C3C constructs it; type name
 * unknown). */
class UnkMotionHandImpl_800B0C3C;

/* Player::Shadow::MotionHand (class name and Task base from RTTI): a task that ShadowMotion creates
 * (0x800B4BA8) and forwards calls to. Method names are placeholders; parameter and return types
 * follow ShadowMotion's calls and the recovered bodies. Preconditions: the owner shared_ptr passed
 * to the constructor must be non-null, and the internal implementation allocation must succeed
 * (all forwarding methods dereference m_impl without a null check). */
class MotionHand : public Task {
  public:
    MotionHand(Task *parent, const boost::shared_ptr<PlayerBase> &owner,
               const UnkMotionResources_800B0D3C &resources);

    /* Removes the active hand pair's clumps from their RenderWare worlds (behaviour inferred). */
    void fn_800AFFF0();
    /* Attaches the active hand pair's clumps to their RenderWare worlds (behaviour inferred). */
    void fn_800B0014();
    /* Writes pair 0's left and right play-work pointers into first and second (behaviour from
     * body). The returned pointers are borrowed from this task's owned play-work storage and remain
     * valid only while this task and its play works stay alive (slots may be null if resource
     * loading did not create them). */
    void fn_800B0038(_stMtnPlayWork *&first, _stMtnPlayWork *&second);
    /* Returns the first non-null motion node matrix pointer for nodeId across the 5 hand play
     * works, or null when none matches (behaviour from body; used by ShadowMotion at 0x800B43F0).
     * The returned pointer is borrowed from the matching play work's transform storage and remains
     * valid only while that play work stays alive and its storage is valid. */
    Fn8040Matrix34 *fn_800B0084(int nodeId);
    /* Sets the requested frame for the next update step (behaviour from body). Precondition: if
     * arg0 >= 0.0f, both hands of the active pair must have live (non-null) play works on the next
     * fn_800B01E4 call, which passes them to stMtnRequestCurrentFrame without null checks (resource
     * loading can leave play-work slots null). */
    void fn_800B00F0(float arg0);
    /* Applies external left/right hand motion IDs from arg0 (truncated to u16; arg1 is unused;
     * behaviour from body). Precondition: both pair-0 play-work pointers must be live (non-null),
     * because fn_80417568 and stMtnControlWorkFlag are called on them before later null tests
     * (resource loading can leave play-work slots null). */
    void fn_800B0124(const UnkExternalMotionArgs_8009A6A4 &arg0, float arg1);
    /* Requests hand motion state arg0 with blend duration arg1 when arg0 differs from the target
     * state (behaviour from body). Precondition: arg0 must be in 0..14 (indexed into the 15-entry
     * hand motion table without a bounds check). */
    void fn_800B0148(int arg0, float arg1);
    /* Selects active hand pair index arg0, updates world attachment and poses, and detaches them
     * again when owner->fn_80073A20() returns true (behaviour from body). Preconditions: arg0 must
     * be in 0..3 (indexed into the 4-entry pair array without a bounds check); when
     * owner->field_0x230 is non-null, this runs the same pose update as fn_800B01E4, so for any
     * selected hand without an animation controller whose clump is non-null, the motion record's
     * matrix pointer and the clump's parent RwFrame must be non-null. */
    void fn_800B019C(int arg0);
    /* Appends the active hand pair's non-null clump pointers to objects (behaviour from body). */
    void fn_800B01C0(std::vector<void *> &objects);
    /* Steps the active hand pair's animations and advances state on completion (behaviour from
     * body). Preconditions when active and owner->field_0x230 is non-null: owner->field_0x60 must
     * point to at least 2 floats (reads index 1 as frame speed); if a nonnegative frame was
     * requested via fn_800B00F0, both active hand play-work pointers must be live (non-null) before
     * stMtnRequestCurrentFrame is called; and for any active hand without an animation controller
     * whose clump is non-null, the motion record's matrix pointer and the clump's parent RwFrame
     * must be non-null. */
    void fn_800B01E4();

    virtual ~MotionHand();
    virtual void Update(float dt);

    /* 0x28 */ boost::scoped_ptr<UnkMotionHandImpl_800B0C3C> m_impl;

  private:
    /* Copying is disabled: Task's tree links and boost::scoped_ptr cannot be copied. Declared and
     * not defined. */
    MotionHand(const MotionHand &);
    MotionHand &operator=(const MotionHand &);
};
CHECK_SIZEOF(MotionHand, 0x30);

} // namespace Shadow
} // namespace Player

#endif
