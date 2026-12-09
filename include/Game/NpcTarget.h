#ifndef GAME_NPCTARGET_H
#define GAME_NPCTARGET_H

#include "Game/PlayerTargetBase.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class Target;

namespace Player {
namespace Npc {

class Npc;
class UnkNpcTargetImpl_802074E0;

/* Player::Npc::NpcTarget (class name from RTTI, base Player::PlayerTargetBase): an NPC's target
 * tracking (USA 0x80206F20..0x8020751C). Each update finds the target nearest to the NPC among the
 * kinds it looks for. Holds a Pimpl object at 0x18 (0x18 bytes) allocated in the constructor.
 * Preconditions: npc passed to the constructor must be non-null, and the impl allocation must
 * succeed (its Init is called without a null check). UnkSlot1 needs a live target manager from
 * fn_80060058() and a successful TargetSearchList allocation from CreateSearchList(). */
class NpcTarget : public PlayerTargetBase {
  public:
    explicit NpcTarget(const boost::shared_ptr<Npc> &npc);
    virtual ~NpcTarget();

    /* Steps PlayerTargetBase::UnkSlot1() and searches for the nearest target. */
    virtual void UnkSlot1();
    /* Returns the target that the last UnkSlot1 found (empty before the first search or when
     * none was found). It is a weak pointer: the target can expire after the search. */
    virtual boost::weak_ptr<Target> UnkSlot8();

  private:
    /* Copying is disabled: owns a scoped_ptr to the impl object. Declared and not defined. */
    NpcTarget(const NpcTarget &);
    NpcTarget &operator=(const NpcTarget &);

    /* 0x18 */ boost::scoped_ptr<UnkNpcTargetImpl_802074E0> m_impl;
};
CHECK_SIZEOF(NpcTarget, 0x1C);

} // namespace Npc
} // namespace Player

#endif
