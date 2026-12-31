#ifndef GAME_PLAYER_NPC_NPCTARGET_H
#define GAME_PLAYER_NPC_NPCTARGET_H

#include "Game/Player/PlayerTargetBase.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class Target;

namespace Player {
namespace Npc {

class Npc;

/* Player::Npc::NpcTarget (class name from RTTI, base Player::PlayerTargetBase): an NPC's target
 * tracking (USA 0x80206F20..0x8020751C). Each update finds the target nearest to the NPC among the
 * kinds it looks for. Holds a Pimpl object (Impl, name inferred) at 0x18 (0x18 bytes) allocated in
 * the constructor. Preconditions: npc passed to the constructor must be non-null, and the impl
 * allocation must succeed (its Init is called without a null check). Update needs a live target
 * manager from TargetManager::Instance() and a successful TargetSearchList allocation from
 * CreateSearchList(). */
class NpcTarget : public PlayerTargetBase {
  public:
    class Impl;

    explicit NpcTarget(const boost::shared_ptr<Npc> &npc);
    virtual ~NpcTarget();

    /* Steps PlayerTargetBase::Update() and searches for the nearest target. */
    virtual void Update();
    /* Returns the target that the last Update found (empty before the first search or when none
     * was found). It is a weak pointer: the target can expire after the search. */
    virtual boost::weak_ptr<Target> GetNearestTarget();

  private:
    /* Copying is disabled: owns a scoped_ptr to the impl object. Declared and not defined. */
    NpcTarget(const NpcTarget &);
    NpcTarget &operator=(const NpcTarget &);

    /* 0x18 */ boost::scoped_ptr<Impl> m_impl;
};
CHECK_SIZEOF(NpcTarget, 0x1C);

} // namespace Npc
} // namespace Player

#endif
